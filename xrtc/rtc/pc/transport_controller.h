#ifndef XRTCSDK_XRTC_RTC_PC_TRANSPORT_CONTROLLER_H_
#define XRTCSDK_XRTC_RTC_PC_TRANSPORT_CONTROLLER_H_

#include <ice/ice_agent.h>

namespace xrtc
{

    class SessionDescription;

    class TransportController : public sigslot::has_slots<> // 管理传输通道
    {
    public:
        TransportController();
        ~TransportController();

        int SetRemoteSDP(SessionDescription *desc);
        int SetLocalSDP(SessionDescription *desc);
        int SendPacket(const std::string &transport_name, const char *data, size_t len);

        sigslot::signal2<TransportController *, ice::IceTransportState>
            SignalIceState;
        sigslot::signal4<TransportController *, const char *, size_t, int64_t>
            SignalRtpPacketReceived; // 收到rtp包信号
        sigslot::signal4<TransportController *, const char *, size_t, int64_t>
            SignalRtcpPacketReceived; // 收到rtcp包信号

    private:
        void OnIceState(ice::IceAgent *, ice::IceTransportState ice_state);
        void OnReadPacket(ice::IceAgent *, const std::string &, int,
                          const char *data, size_t len, int64_t ts);

    private:
        ice::IceAgent *ice_agent_; // 帮助建立ice通道
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_PC_TRANSPORT_CONTROLLER_H_