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
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

using OHOS::DistributedHardware::MicrophoneGrantStore;
namespace {
constexpr size_t DEVICE_ID_LENGTH = 64;
constexpr int REMEMBERED_STARTS = 20;
constexpr mode_t SECURE_MODE = 0600;
constexpr mode_t INSECURE_MODE = 0644;
constexpr uid_t UNPRIVILEGED_UID = 65534;
constexpr int RELOAD_ARGUMENTS = 5;
constexpr int DIRECTORY_ARGUMENT = 2;
constexpr int PERSISTENT_ARGUMENT = 3;
constexpr int DEVICE_ARGUMENT = 4;
void Require(bool condition, const char *message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}
std::string Contents(const std::string &path)
{
    std::ifstream stream(path);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}
void TestProcessReload(const std::string &temporary, const std::string &persistent, const std::string &id)
{
    pid_t child = fork();
    Require(child >= 0, "fork restart verification");
    if (child == 0) {
        execl("/proc/self/exe", "persistent-consent-test", "reload", temporary.c_str(), persistent.c_str(), id.c_str(),
            static_cast<char *>(nullptr));
        _exit(1);
    }
    int status = 0;
    Require(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0,
        "fresh process did not reload explicit consent");
}
void TestUnprivileged(const std::string &temporary, const std::string &persistent, const std::string &id)
{
    pid_t child = fork();
    Require(child >= 0, "fork unprivileged verification");
    if (child == 0) {
        if (setgid(UNPRIVILEGED_UID) != 0 || setuid(UNPRIVILEGED_UID) != 0) {
            _exit(1);
        }
        MicrophoneGrantStore store(temporary, persistent);
        _exit(!store.Remember(id) && !store.Revoke(id) && !store.Consume(id) ? 0 : 1);
    }
    int status = 0;
    Require(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0,
        "unprivileged process managed remembered consent");
}
void TestDamagedConsent(MicrophoneGrantStore &store, const std::string &path, const std::string &id)
{
    Require(chmod(path.c_str(), INSECURE_MODE) == 0 && !store.Consume(id), "insecure record accepted");
    Require(chmod(path.c_str(), SECURE_MODE) == 0, "restore file mode");
    {
        std::ofstream file(path);
        file << "2 microphone trailing-data\n";
    }
    Require(!store.Consume(id), "damaged remembered consent accepted");
    Require(store.Remember(id), "replace damaged consent");
    Require(unlink(path.c_str()) == 0 && symlink(".lock", path.c_str()) == 0, "create symlink fixture");
    Require(!store.Consume(id), "symlink consent accepted");
    Require(store.Revoke(id), "revoke symlink fixture");
}
void TestRememberedConsent()
{
    char name[] = "/tmp/daudio-remembered-XXXXXX";
    Require(mkdtemp(name) != nullptr, "isolated consent directory");
    std::string parent(name);
    const std::string temporary = parent + "/temporary";
    const std::string persistent = parent + "/remembered";
    const std::string id(DEVICE_ID_LENGTH, 'c');
    MicrophoneGrantStore store(temporary, persistent);
    Require(!store.Consume(id) && !store.Remember("../invalid"), "missing or invalid consent accepted");
    Require(store.Remember(id), "explicit durable consent failed");
    const auto initial = Contents(persistent + "/" + id);
    for (int index = 0; index < REMEMBERED_STARTS; ++index) {
        Require(store.Consume(id), "remembered consent was consumed or expired");
    }
    Require(Contents(persistent + "/" + id) == initial, "starts rewrote durable consent");
    TestProcessReload(temporary, persistent, id);
    TestUnprivileged(temporary, persistent, id);
    TestDamagedConsent(store, persistent + "/" + id, id);
    Require(!MicrophoneGrantStore(temporary, persistent).Consume(id), "revoked consent survived reload");
    unlink((persistent + "/.lock").c_str());
    rmdir(persistent.c_str());
    rmdir(parent.c_str());
}
} // namespace
int main(int argc, char **argv)
{
    try {
        Require(geteuid() == 0, "requires isolated administrator test environment");
        if (argc == RELOAD_ARGUMENTS && std::string(argv[1]) == "reload") {
            MicrophoneGrantStore store(argv[DIRECTORY_ARGUMENT], argv[PERSISTENT_ARGUMENT]);
            Require(store.Consume(argv[DEVICE_ARGUMENT]), "reloaded store denied remembered consent");
        } else {
            TestRememberedConsent();
            std::cout << "PASS: persistent consent, fresh process reload, repeated starts, revoke and unsafe records\n";
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
