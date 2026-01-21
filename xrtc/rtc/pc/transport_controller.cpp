#include "xrtc/rtc/pc/transport_controller.h"

#include "xrtc/base/xrtc_global.h"
#include "xrtc/rtc/pc/session_description.h"
#include "xrtc/rtc/modules/rtp_rtcp/rtp_utils.h"

namespace xrtc
{

    TransportController::TransportController() : ice_agent_(new ice::IceAgent(XRTCGlobal::Instance()->network_thread(),  // 要传入一个线程和一个端口
                                                                              XRTCGlobal::Instance()->port_allocator())) // port_allocator全局的端口分配器
    {
        ice_agent_->SignalIceState.connect(this,
                                           &TransportController::OnIceState); // 链接ice的链接状态 ，OnIceState处理方法
        ice_agent_->SignalReadPacket.connect(this,
                                             &TransportController::OnReadPacket); // 获得网络上的连接数据，OnReadPacket处理网络数据
    }

    TransportController::~TransportController()
    {
        if (ice_agent_)
        {
            ice_agent_->Destroy();
            ice_agent_ = nullptr;
        }
    }

    int TransportController::SetRemoteSDP(SessionDescription *desc)
    {
        if (!desc)
        {
            return -1;
        }

        for (auto content : desc->contents()) // 遍历M行，根据m行创建传输通道
        {
            std::string mid = content->mid();
            if (desc->IsBundle(mid) && mid != desc->GetFirstBundleId()) // 由于bundle了，所以audio和video复用一个mid
            {
                continue;
            }

            // 创建ICE transport
            // RTCP, 默认开启a=rtcp:mux
            ice_agent_->CreateIceTransport(mid, 1); // 1: RTP

            // 设置ICE param
            auto td = desc->GetTransportInfo(mid); // 通过mid找到它的传输描述符对象
            if (td)
            {
                ice_agent_->SetRemoteIceParams(mid, 1, ice::IceParameters(td->ice_ufrag, td->ice_pwd));
            }

            // 设置ICE candidate
            for (auto candidate : content->candidates())
            {
                ice_agent_->AddRemoteCandidate(mid, 1, candidate);
            }
        }

        return 0;
    }

    int TransportController::SetLocalSDP(SessionDescription *desc) // 同时拿到本地sdp和远端的sdp
    {
        if (!desc)
        {
            return -1;
        }

        for (auto content : desc->contents()) // 遍历m行
        {
            std::string mid = content->mid();
            if (desc->IsBundle(mid) && mid != desc->GetFirstBundleId())
            {
                continue;
            }

            auto td = desc->GetTransportInfo(mid);
            if (td)
            {
                ice_agent_->SetIceParams(mid, 1,
                                         ice::IceParameters(td->ice_ufrag, td->ice_pwd)); // 把本地的ice设置到ice_agent_当中
            }
        }

        ice_agent_->GatheringCandidate(); // 执行连通性检查和一系列的动作

        return 0;
    }

    int TransportController::SendPacket(const std::string &transport_name,
                                        const char *data, size_t len)
    {
        return ice_agent_->SendPacket(transport_name, 1, data, len);
    }

    void TransportController::OnIceState(ice::IceAgent *,
                                         ice::IceTransportState ice_state)
    {
        SignalIceState(this, ice_state); // 往PeerConnection也发送一个信号，传递两个参数
    }

    void TransportController::OnReadPacket(ice::IceAgent *, const std::string &, int,
                                           const char *data, size_t len, int64_t ts)
    {
        auto array_view = rtc::MakeArrayView<const uint8_t>((const uint8_t *)data, len); // 先把data构建成ArrayView这种结构
        RtpPacketType packet_type = InferRtpPacketType(array_view);                      // 判断是RTCP数据还是rtp数据
        if (RtpPacketType::kUnknown == packet_type)
        {
            return;
        }

        if (RtpPacketType::kRtcp == packet_type)
        {
            SignalRtcpPacketReceived(this, data, len, ts);
        }
        else if (RtpPacketType::kRtp == packet_type)
        {
            SignalRtpPacketReceived(this, data, len, ts);
        }
    }

} // namespace xrtc