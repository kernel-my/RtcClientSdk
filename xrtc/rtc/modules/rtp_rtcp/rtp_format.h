#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H_

#include <memory>
#include <vector>

#include <api/video/video_codec_type.h> //定义了不同的编解码类型
#include <api/array_view.h>

namespace xrtc
{

    class RtpPacketToSend;

    class RtpPacketizer // rtp/rtcp打包的基类
    {
    public:
        struct PayloadLimits // 设置负载大小的限制
        {
            int max_payload_len = 1200;          // 给rtp头部预留空间
            int single_packet_reduction_len = 0; // 单个包预留的长度
            int first_packet_reduction_len = 0;  // 第一个包需要减掉的长度
            int last_packet_reduction_len = 0;
        }; // 如果一个NALU拆分多个rtp包去发送的话，拆分的第一个包和最后一个包，头部占用的大小不是一样的，如果要做精细化的控制，需要设置这几个参数，提升传输效率

        struct Config
        {
            PayloadLimits limits;
        };

        static std::unique_ptr<RtpPacketizer> Create(webrtc::VideoCodecType type,
                                                     rtc::ArrayView<const uint8_t> payload,
                                                     const RtpPacketizer::Config &config); // 工厂方法用来创造不同类型编码的打包方式

        std::vector<int> SplitAboutEqual(size_t payload_size, const PayloadLimits &limits); // 分割成几个包每个包占用的大小是多少

        virtual ~RtpPacketizer() = default;
        virtual size_t NumPackets() = 0;                      // NALU最终打包的个数
        virtual bool NextPacket(RtpPacketToSend *packet) = 0; // 不断获取打包后的数据
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H_