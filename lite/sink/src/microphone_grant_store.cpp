/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "microphone_grant_store.h"
#include <cerrno>
#include <fcntl.h>
#include <sstream>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <utility>
namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr uint64_t MAX_GRANT_US = 300ULL * 1000000ULL;
constexpr uint32_t MAX_USES = 16;
class Fd final {
public:
    explicit Fd(int fd) : value(fd) {}
    ~Fd() { if (value >= 0) { close(value); } }
    Fd(const Fd &) = delete;
    Fd &operator=(const Fd &) = delete;
    int value;
};
uint64_t Now()
{
    timespec time {};
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0 || time.tv_sec < 0) { return 0; }
    return static_cast<uint64_t>(time.tv_sec) * 1000000ULL + time.tv_nsec / 1000;
}
std::string Key(const std::string &id)
{
    if (id.size() != 64U) { return {}; }
    std::string key;
    for (unsigned char c : id) {
        if (c >= 'A' && c <= 'F') { c += 'a' - 'A'; }
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) { return {}; }
        key.push_back(static_cast<char>(c));
    }
    return key;
}
bool SecureFile(int fd)
{
    struct stat info {};
    return fd >= 0 && fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_uid == 0 &&
        (info.st_mode & 0777) == 0600 && info.st_nlink == 1 && info.st_size <= 128;
}
int Lock(int directory)
{
    int fd = openat(directory, ".lock", O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, 0600);
    if (!SecureFile(fd) || flock(fd, LOCK_EX | LOCK_NB) != 0) {
        if (fd >= 0) { close(fd); }
        return -1;
    }
    return fd;
}
bool WriteGrant(int directory, const std::string &key, uint64_t expires, uint32_t uses)
{
    const std::string temp = ".grant-" + std::to_string(getpid()) + "-" + std::to_string(Now());
    Fd fd(openat(directory, temp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600));
    if (fd.value < 0) { return false; }
    const std::string data = "1 " + std::to_string(expires) + " " + std::to_string(uses) + "\n";
    size_t sent = 0;
    while (sent < data.size()) {
        ssize_t count = write(fd.value, data.data() + sent, data.size() - sent);
        if (count < 0 && errno == EINTR) { continue; }
        if (count <= 0) { unlinkat(directory, temp.c_str(), 0); return false; }
        sent += static_cast<size_t>(count);
    }
    const bool ok = SecureFile(fd.value) && renameat(directory, temp.c_str(), directory, key.c_str()) == 0;
    if (!ok) { unlinkat(directory, temp.c_str(), 0); }
    return ok;
}
}
MicrophoneGrantStore::MicrophoneGrantStore(std::string directory) : directory_(std::move(directory)) {}
int MicrophoneGrantStore::OpenDirectory(bool create) const
{
    if (geteuid() != 0) { return -1; }
    const auto slash = directory_.find_last_of('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 == directory_.size()) { return -1; }
    Fd parent(open(directory_.substr(0, slash).c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    struct stat info {};
    if (parent.value < 0 || fstat(parent.value, &info) != 0 || info.st_uid != 0 ||
        (info.st_mode & 0022) != 0) { return -1; }
    const std::string name = directory_.substr(slash + 1);
    if (name == "." || name == "..") { return -1; }
    if (create && mkdirat(parent.value, name.c_str(), 0700) != 0 && errno != EEXIST) { return -1; }
    int fd = openat(parent.value, name.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 || fstat(fd, &info) != 0 || info.st_uid != 0 || (info.st_mode & 0777) != 0700) {
        if (fd >= 0) { close(fd); }
        return -1;
    }
    return fd;
}
bool MicrophoneGrantStore::Grant(const std::string &id, uint32_t seconds, uint32_t uses) const
{
    const std::string key = Key(id);
    const uint64_t now = Now();
    if (key.empty() || seconds < 1 || seconds > 300 || uses < 1 || uses > MAX_USES || now == 0) { return false; }
    Fd directory(OpenDirectory(true));
    if (directory.value < 0) { return false; }
    Fd lock(Lock(directory.value));
    return lock.value >= 0 && WriteGrant(directory.value, key, now + seconds * 1000000ULL, uses);
}
bool MicrophoneGrantStore::Revoke(const std::string &id) const
{
    const std::string key = Key(id);
    if (key.empty()) { return false; }
    Fd directory(OpenDirectory(false));
    if (directory.value < 0) { return false; }
    Fd lock(Lock(directory.value));
    return lock.value >= 0 && (unlinkat(directory.value, key.c_str(), 0) == 0 || errno == ENOENT);
}
bool MicrophoneGrantStore::Consume(const std::string &id) const
{
    const std::string key = Key(id);
    if (key.empty()) { return false; }
    Fd directory(OpenDirectory(false));
    if (directory.value < 0) { return false; }
    Fd lock(Lock(directory.value));
    if (lock.value < 0) { return false; }
    Fd file(openat(directory.value, key.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK));
    if (!SecureFile(file.value)) { return false; }
    char data[129] = {};
    ssize_t count;
    do { count = read(file.value, data, sizeof(data) - 1); } while (count < 0 && errno == EINTR);
    if (count <= 0 || count >= 128) { return false; }
    std::istringstream input(std::string(data, static_cast<size_t>(count)));
    uint32_t version = 0, uses = 0;
    uint64_t expires = 0;
    std::string extra;
    if (!(input >> version >> expires >> uses) || (input >> extra) || version != 1 || uses < 1 ||
        uses > MAX_USES) { return false; }
    const uint64_t now = Now();
    if (now == 0 || expires <= now || expires - now > MAX_GRANT_US) { return false; }
    // Consume under the same lock used by the administrator tool. Failed
    // consumption never authorizes capture, and an expired grant never renews.
    return uses == 1 ? unlinkat(directory.value, key.c_str(), 0) == 0 :
        WriteGrant(directory.value, key, expires, uses - 1);
}
} // namespace DistributedHardware
} // namespace OHOS
