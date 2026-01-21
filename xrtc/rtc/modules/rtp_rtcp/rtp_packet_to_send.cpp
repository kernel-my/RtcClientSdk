#include "xrtc/rtc/modules/rtp_rtcp/rtp_packet_to_send.h"

namespace xrtc {

RtpPacketToSend::RtpPacketToSend() :
    RtpPacket()
{
}

RtpPacketToSend::RtpPacketToSend(const RtpHeaderExtensionMap* externsions):
    RtpPacket(externsions)
{
}

RtpPacketToSend::RtpPacketToSend(const RtpHeaderExtensionMap* externsions,size_t capacity) :
    RtpPacket(externsions,capacity)
{
}

} // namespace xrtc