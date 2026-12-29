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


// Linux host regression: production policy, controller, transport and parser;
// only hardware capture and the underlying SoftBus C functions are substituted.
#include <bits/stdc++.h>
#define private public
#include "audio_sink_controller.h"
#undef private
#include "microphone_access_policy.h"
#include "softbus_transport.h"
#include "socket.h"
#include "wire_encoder.h"
using namespace OHOS;
using namespace OHOS::DistributedHardware;
namespace {
ISocketListener listener {};
std::atomic<int> nextSocket {10};
std::atomic<int> frames {0};
const std::string PEER(64,'a');
const std::string OTHER(64,'b');
void Require(bool value, const char *message) { if (!value) { throw std::runtime_error(message); } }
template<class F> void Until(F predicate) {
    auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while (!predicate()) {
        Require(std::chrono::steady_clock::now()<end,"observation timed out");
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}
struct Counts { std::atomic<int> opens{0}, starts{0}, stops{0}, closes{0}; };
class Capture : public ICaptureSource {
public:
    explicit Capture(std::shared_ptr<Counts> counts): counts_(std::move(counts)) {}
    int32_t Open(const CaptureFormat &) override { ++counts_->opens; return DAUDIO_OK; }
    int32_t Start() override { ++counts_->starts; return DAUDIO_OK; }
    int32_t Stop() override { ++counts_->stops; return DAUDIO_OK; }
    int32_t Close() override { ++counts_->closes; return DAUDIO_OK; }
    int32_t ReadFrame(uint8_t *buffer,size_t len,size_t &read) override {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        read=std::min(len,size_t(3840)); std::fill(buffer,buffer+read,1); return DAUDIO_OK;
    }
private: std::shared_ptr<Counts> counts_;
};
class Decision : public IAccessListener {
public:
    std::function<void(const std::string &)> handler;
    std::atomic<int> requests{0};
    void OnRequestHardwareAccess(const std::string &id,AuthDeviceInfo info,const DHType type,
        const std::string &) override {
        Require(info.networkId==PEER && type==DHType::AUDIO,"wrong authorization resource/peer");
        ++requests; handler(id);
    }
};
std::shared_ptr<MicrophoneAccessPolicy> Policy() {
    auto seq=std::make_shared<std::atomic<int>>(0);
    return std::make_shared<MicrophoneAccessPolicy>([](const std::string &peer) {
        return peer==PEER ? std::string(64,'c') : std::string();
    },[seq] {return "host-request-"+std::to_string(++*seq);});
}
void SendControl(int socket,uint32_t type) {
    std::string message;
    Require(WireEncoder().EncodeControl(type,"{}",PEER,message)==0,"encode failed");
    listener.OnBytes(socket,message.data(),static_cast<uint32_t>(message.size()));
}
void BindPeer(int socket,const std::string &peer) {
    PeerSocketInfo info {};info.networkId=const_cast<char *>(peer.c_str()); info.dataType=HOST_BYTES;
    listener.OnBind(socket,info);
}
}
extern "C" {
int32_t Socket(SocketInfo) {return nextSocket++;}
int32_t Listen(int32_t,const QosTV *,uint32_t,const ISocketListener *cb) {listener=*cb;return 0;}
int32_t Bind(int32_t,const QosTV *,uint32_t,const ISocketListener *) {return 0;}
void Shutdown(int32_t) {}
int32_t SendBytes(int32_t,const void *,uint32_t) {return 0;}
int32_t SendStream(int32_t,const StreamData *,const StreamData *,const StreamFrameInfo *) {++frames;return 0;}
}
int main()
{
    try {
        auto policy=Policy();
        Require(!policy->IsAllowed(PEER),"missing listener allowed access");
        Require(!policy->IsAllowed(OTHER),"unknown identity allowed access");
        auto decision=std::make_shared<Decision>();
        Require(policy->SetListener(sptr<IAccessListener>(decision.get()),1,"host.authorizer")==0,"listener registration");
        decision->handler=[policy](const std::string &id) {
            Require(policy->SetResult("forged",true)==DAUDIO_ERR_PERMISSION,"forged grant accepted");
            Require(policy->SetResult(id,false)==0,"deny decision rejected");
            Require(policy->SetResult(id,true)==DAUDIO_ERR_PERMISSION,"duplicate decision changed outcome");
        };
        Require(!policy->IsAllowed(PEER),"explicit deny allowed access");
        decision->handler=[](const std::string &) {};
        Require(!policy->IsAllowed(PEER),"authorization timeout allowed access");
        auto counts=std::make_shared<Counts>();
        auto controller=std::make_shared<AudioSinkController>(std::make_shared<Capture>(counts));
        controller->SetCaptureFactory([counts] { return std::make_shared<Capture>(counts); });
        controller->SetMicrophoneAccessCheck([policy](const std::string &peer) {return policy->IsAllowed(peer);});
        policy->Reset();
        Require(controller->Start(PEER)==DAUDIO_ERR_PERMISSION && counts->opens==0 && counts->starts==0,
            "unauthorized request reached hardware");
        policy->SetListener(sptr<IAccessListener>(decision.get()),1,"host.authorizer");
        decision->handler=[policy](const std::string &id) {Require(policy->SetResult(id,true)==0,"grant rejected");};
        std::weak_ptr<AudioSinkController> weak=controller;
        auto transport=std::make_shared<SoftbusTransport>([weak](const TransportEvent &event) {
            auto current=weak.lock();if(current)current->OnTransportEvent(event);
        },nullptr,[] {return std::string(64,'d');});
        Require(controller->SetTransport(transport)==0 && controller->OpenControl()==0,"control open failed");
        BindPeer(100,PEER);
        const auto owner=transport->GetControlSessionId(PEER);Require(owner!=0,"missing real owner");
        BindPeer(200,OTHER);
        Require(transport->GetControlSessionId(OTHER)==0 && transport->GetControlSessionId(PEER)==owner,
            "second peer replaced owner");
        for(int round=0;round<3;++round) {
            SendControl(100,OPEN_MIC);
            Until([&] {return controller->GetState()==AudioSinkState::RUNNING;});
            Until([] {return frames.load()>0;});
            SendControl(200,CLOSE_MIC);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            Require(controller->GetState()==AudioSinkState::RUNNING,"foreign close stopped capture");
            SendControl(100,CLOSE_MIC);
            Until([&] {return controller->GetState()==AudioSinkState::IDLE;});
        }
        Require(counts->starts==3 && counts->stops==3 && counts->closes==3,"three start/stop cycles incomplete");
        std::string late;
        std::mutex lateMutex;
        decision->handler=[&](const std::string &id) { std::lock_guard<std::mutex> lock(lateMutex);late=id; };
        SendControl(100,OPEN_MIC);
        Until([&] {std::lock_guard<std::mutex> lock(lateMutex);return !late.empty();});
        listener.OnShutdown(100,HOST_REMOTE_CLOSE);
        {std::lock_guard<std::mutex> lock(lateMutex);policy->SetResult(late,true);}
        Until([&] {return controller->GetState()==AudioSinkState::IDLE;});
        Require(counts->opens==3,"late grant on disconnected session started hardware");
        {
            std::lock_guard<std::mutex> lock(controller->mutex_);
            controller->events_.clear();
            for(int n=0;n<10000;++n) {
                AudioSinkController::PendingEvent event;
                event.kind=AudioSinkController::Event::OPEN;event.dstDevId=std::to_string(n);
                event.content=std::string(2048,'x');controller->EnqueueEventLocked(event);
            }
            Require(controller->events_.size()<=24,"event count unbounded");
            size_t bytes=0;for(const auto &e:controller->events_)bytes+=e.content.size()+e.dstDevId.size();
            Require(bytes<=128U*1024U,"event bytes unbounded");
            AudioSinkController::PendingEvent stop;stop.kind=AudioSinkController::Event::CLOSE;
            stop.content=std::string(128U*1024U+1,'x');
            controller->EnqueueEventLocked(stop);
            Require(controller->emergencyStop_,"saturated queue lost stop fallback");
            controller->events_.clear();controller->emergencyStop_=false;
        }
        controller->Close();controller.reset();transport.reset();
        std::cout<<"PASS: deny/identity/forgery/duplicate/timeout; authorized three cycles; foreign session; stale grant; bounded queue and stop fallback\n";
        return 0;
    } catch(const std::exception &e) {std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}
