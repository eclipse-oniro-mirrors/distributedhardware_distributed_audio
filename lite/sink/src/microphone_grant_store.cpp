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
#include <ctime>
#include <fcntl.h>
#include <limits>
#include <sstream>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
namespace OHOS {
namespace DistributedHardware {
namespace {
constexpr uint64_t MAX_GRANT_US = 300ULL * 1000000ULL;
constexpr uint32_t MAX_USES = 16;
constexpr uint32_t MAX_SECONDS = 300;
constexpr uint64_t MICROSECONDS_PER_SECOND = 1000000;
constexpr uint64_t NANOSECONDS_PER_MICROSECOND = 1000;
constexpr size_t DEVICE_ID_LENGTH = 64;
constexpr mode_t FILE_MODE = 0600;
constexpr mode_t DIRECTORY_MODE = 0700;
constexpr mode_t PERMISSION_MASK = 0777;
constexpr mode_t UNSAFE_PARENT_MODE = 0022;
constexpr size_t MAX_RECORD_BYTES = 128;
constexpr uint32_t TEMPORARY_VERSION = 1;
const std::string REMEMBERED_RECORD = "2 microphone\n";
class Fd final {
  public:
    explicit Fd(int fd) : value(fd)
    {
    }
    ~Fd()
    {
        if (value >= 0) {
            close(value);
        }
    }
    Fd(const Fd &) = delete;
    Fd &operator=(const Fd &) = delete;
    int value;
};
uint64_t Now()
{
    timespec time{};
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0 || time.tv_sec < 0) {
        return 0;
    }
    if (static_cast<uint64_t>(time.tv_sec) > std::numeric_limits<uint64_t>::max() / MICROSECONDS_PER_SECOND - 1) {
        return 0;
    }
    return static_cast<uint64_t>(time.tv_sec) * MICROSECONDS_PER_SECOND + time.tv_nsec / NANOSECONDS_PER_MICROSECOND;
}
std::string Key(const std::string &id)
{
    if (id.size() != DEVICE_ID_LENGTH) {
        return {};
    }
    std::string key;
    for (unsigned char c : id) {
        if (c >= 'A' && c <= 'F') {
            c += 'a' - 'A';
        }
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return {};
        }
        key.push_back(static_cast<char>(c));
    }
    return key;
}
bool SecureFile(int fd)
{
    struct stat info {};
    return fd >= 0 && fstat(fd, &info) == 0 && S_ISREG(info.st_mode) && info.st_uid == 0 &&
        (info.st_mode & PERMISSION_MASK) == FILE_MODE && info.st_nlink == 1 && info.st_size >= 0 &&
        info.st_size <= static_cast<off_t>(MAX_RECORD_BYTES);
}
int Lock(int directory)
{
    int fd = openat(directory, ".lock", O_RDWR | O_CREAT | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, FILE_MODE);
    if (!SecureFile(fd) || flock(fd, LOCK_EX | LOCK_NB) != 0) {
        if (fd >= 0) {
            close(fd);
        }
        return -1;
    }
    return fd;
}
bool WriteRecord(int directory, const std::string &key, const std::string &data, bool durable)
{
    const std::string temp = ".grant-" + std::to_string(getpid()) + "-" + std::to_string(Now());
    Fd fd(openat(directory, temp.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, FILE_MODE));
    if (fd.value < 0) {
        return false;
    }
    size_t sent = 0;
    while (sent < data.size()) {
        ssize_t count = write(fd.value, data.data() + sent, data.size() - sent);
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            unlinkat(directory, temp.c_str(), 0);
            return false;
        }
        sent += static_cast<size_t>(count);
    }
    bool ok = SecureFile(fd.value) && (!durable || fsync(fd.value) == 0) &&
        renameat(directory, temp.c_str(), directory, key.c_str()) == 0;
    if (ok && durable) {
        ok = fsync(directory) == 0;
    }
    if (!ok) {
        unlinkat(directory, temp.c_str(), 0);
    }
    return ok;
}
bool WriteGrant(int directory, const std::string &key, uint64_t expires, uint32_t uses)
{
    const std::string data = "1 " + std::to_string(expires) + " " + std::to_string(uses) + "\n";
    return WriteRecord(directory, key, data, false);
}
} // namespace
MicrophoneGrantStore::MicrophoneGrantStore(std::string directory, std::string persistentDirectory)
    : directory_(std::move(directory)), persistentDirectory_(std::move(persistentDirectory))
{
}
int MicrophoneGrantStore::OpenDirectory(bool create, const std::string &path) const
{
    errno = EACCES;
    if (geteuid() != 0) {
        return -1;
    }
    const auto slash = path.find_last_of('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 == path.size()) {
        return -1;
    }
    Fd parent(open(path.substr(0, slash).c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    struct stat info {};
    if (parent.value < 0 || fstat(parent.value, &info) != 0 || info.st_uid != 0 ||
        (info.st_mode & UNSAFE_PARENT_MODE) != 0) {
        return -1;
    }
    const std::string name = path.substr(slash + 1);
    if (name == "." || name == "..") {
        return -1;
    }
    if (create && mkdirat(parent.value, name.c_str(), DIRECTORY_MODE) != 0 && errno != EEXIST) {
        return -1;
    }
    int fd = openat(parent.value, name.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 || fstat(fd, &info) != 0 || info.st_uid != 0 || (info.st_mode & PERMISSION_MASK) != DIRECTORY_MODE) {
        if (fd >= 0) {
            close(fd);
        }
        return -1;
    }
    return fd;
}
bool MicrophoneGrantStore::Grant(const std::string &id, uint32_t seconds, uint32_t uses) const
{
    const std::string key = Key(id);
    const uint64_t now = Now();
    if (key.empty() || seconds < 1 || seconds > MAX_SECONDS || uses < 1 || uses > MAX_USES || now == 0) {
        return false;
    }
    if (now > std::numeric_limits<uint64_t>::max() - seconds * MICROSECONDS_PER_SECOND) {
        return false;
    }
    Fd directory(OpenDirectory(true, directory_));
    if (directory.value < 0) {
        return false;
    }
    Fd lock(Lock(directory.value));
    return lock.value >= 0 && WriteGrant(directory.value, key, now + seconds * MICROSECONDS_PER_SECOND, uses);
}
bool MicrophoneGrantStore::Remember(const std::string &id) const
{
    const std::string key = Key(id);
    if (key.empty()) {
        return false;
    }
    Fd directory(OpenDirectory(true, persistentDirectory_));
    if (directory.value < 0) {
        return false;
    }
    Fd lock(Lock(directory.value));
    return lock.value >= 0 && WriteRecord(directory.value, key, REMEMBERED_RECORD, true);
}
int MicrophoneGrantStore::RememberedState(const std::string &key) const
{
    Fd directory(OpenDirectory(false, persistentDirectory_));
    if (directory.value < 0) {
        return errno == ENOENT ? 0 : -1;
    }
    Fd file(openat(directory.value, key.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK));
    if (file.value < 0) {
        return errno == ENOENT ? 0 : -1;
    }
    if (!SecureFile(file.value)) {
        return -1;
    }
    char data[MAX_RECORD_BYTES + 1] = {};
    ssize_t count = read(file.value, data, sizeof(data) - 1);
    if (count != static_cast<ssize_t>(REMEMBERED_RECORD.size())) {
        return -1;
    }
    return std::string(data, static_cast<size_t>(count)) == REMEMBERED_RECORD ? 1 : -1;
}
bool MicrophoneGrantStore::Remove(const std::string &key, const std::string &path, bool durable) const
{
    Fd directory(OpenDirectory(false, path));
    if (directory.value < 0) {
        return errno == ENOENT && geteuid() == 0;
    }
    Fd lock(Lock(directory.value));
    if (lock.value < 0) {
        return false;
    }
    if (unlinkat(directory.value, key.c_str(), 0) != 0) {
        return errno == ENOENT;
    }
    return !durable || fsync(directory.value) == 0;
}
bool MicrophoneGrantStore::Revoke(const std::string &id) const
{
    const std::string key = Key(id);
    if (key.empty()) {
        return false;
    }
    const bool temporary = Remove(key, directory_, false);
    const bool remembered = Remove(key, persistentDirectory_, true);
    return temporary && remembered;
}
bool MicrophoneGrantStore::Consume(const std::string &id) const
{
    const std::string key = Key(id);
    if (key.empty()) {
        return false;
    }
    const int remembered = RememberedState(key);
    if (remembered != 0) {
        return remembered > 0;
    }
    Fd directory(OpenDirectory(false, directory_));
    if (directory.value < 0) {
        return false;
    }
    Fd lock(Lock(directory.value));
    if (lock.value < 0) {
        return false;
    }
    Fd file(openat(directory.value, key.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK));
    if (!SecureFile(file.value)) {
        return false;
    }
    char data[MAX_RECORD_BYTES + 1] = {};
    ssize_t count = 0;
    do {
        count = read(file.value, data, sizeof(data) - 1);
    } while (count < 0 && errno == EINTR);
    if (count <= 0 || count >= static_cast<ssize_t>(MAX_RECORD_BYTES)) {
        return false;
    }
    std::istringstream input(std::string(data, static_cast<size_t>(count)));
    uint32_t version = 0;
    uint32_t uses = 0;
    uint64_t expires = 0;
    std::string extra;
    if (!(input >> version >> expires >> uses) || (input >> extra) || version != TEMPORARY_VERSION || uses < 1 ||
        uses > MAX_USES) {
        return false;
    }
    const uint64_t now = Now();
    if (now == 0 || expires <= now || expires - now > MAX_GRANT_US) {
        return false;
    }
    // Consume under the same lock used by the administrator tool. Failed
    // consumption never authorizes capture, and an expired grant never renews.
    return uses == 1 ? unlinkat(directory.value, key.c_str(), 0) == 0
                     : WriteGrant(directory.value, key, expires, uses - 1);
}
} // namespace DistributedHardware
} // namespace OHOS
