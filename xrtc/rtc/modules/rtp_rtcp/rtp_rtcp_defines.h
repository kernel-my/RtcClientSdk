#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_DEFINES_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_DEFINES_H_

#include <stdint.h>

namespace xrtc
{
    namespace rtcp {
        class TransportFeedback;
    } //namespace rtcp

    class RtpPacket;

#define IP_PACKET_SIZE 1500

    enum RTPExtensionType: int
    {
        kRtpExtensionNone,
        kRtpExtensionTransportSequenceNumber, //扩展的序列号
        kRtpExtensionNumberOfExtensions, //扩展的个数

    };

    enum RTCPPacketType : uint32_t
    {
        kRtcpReport = 0x0001, // 代表SR和RR的合成包
        kRtcpSr = 0x0002,
        kRtcpRr = 0x0004,
    };

    class RtpPacketCounter // 统计rtp packet包的数量
    {
    public:
        RtpPacketCounter() = default;
        explicit RtpPacketCounter(const RtpPacket &packet);

        void Add(const RtpPacketCounter &other);
        void Subtract(const RtpPacketCounter &other);
        void AddPacket(const RtpPacket &packet);

        size_t header_bytes = 0;  // 头部的大小
        size_t payload_bytes = 0; // 负载的大小
        size_t padding_bytes = 0; // 填充的大小
        uint32_t packets = 0;
    };

    class StreamDataCounter
    {
    public:
        RtpPacketCounter transmmited;   // 统计的是正常的数据包
        RtpPacketCounter retransmitted; // 统计重传的包
    };

    enum class RtpPacketMediaType : size_t // 继承size_t
    {
        kAudio,                  // audio
        kVideo,                  // video
        kRetransmission,         // 重传包
        kForwardErrorCorrection, // 前向纠错的包
        kPadding,                // 填充包
    };

    class TransportFeedbackObserver {

    public:
        virtual ~TransportFeedbackObserver() {}

        virtual void OnTransportFeedback(const rtcp::TransportFeedback& feedback) = 0;
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_DEFINES_H_