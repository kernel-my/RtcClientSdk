#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_PACKET_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_PACKET_H_

#include <stdint.h>

#include <api/function_view.h>
#include <api/array_view.h>

namespace xrtc
{
    namespace rtcp
    {

        class RtcpPacket // rtcp包的基类
        {
        public:
            using PacketReadyCallback = rtc::FunctionView<
                void(rtc::ArrayView<const uint8_t> packet)>; // 回调函数，rtcp包构建完成之后，是通过回调函数告诉调用者

            virtual ~RtcpPacket() {}

            void SetSenderSsrc(uint32_t ssrc)
            {
                sender_ssrc_ = ssrc;
            }

            uint32_t sender_ssrc() const { return sender_ssrc_; }

            virtual size_t BlockLength() const = 0; // 返回RTCP的大小

            virtual bool Create(uint8_t *packet,
                                size_t *index,
                                size_t max_length,
                                PacketReadyCallback callback) const = 0;

        protected:
            static const size_t kHeaderSize = 4;
            RtcpPacket() = default;

            // 创建RTCP的头部
            static void CreateHeader(size_t count_or_fmt,
                                     uint8_t packet_type,
                                     uint16_t block_length,
                                     uint8_t *buffer,
                                     size_t *pos);
            // 带填充的的头部
            static void CreateHeader(size_t count_or_fmt,
                                     uint8_t packet_type,
                                     uint16_t block_length,
                                     bool padding,
                                     uint8_t *buffer,
                                     size_t *pos);

            bool OnBufferFull(uint8_t *packet,
                              size_t *index,
                              PacketReadyCallback callback) const;

            size_t HeaderLength() const;

        private:
            uint32_t sender_ssrc_; // 发送方的ssrc
        };

    } // namespace rtcp

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_RTCP_PACKET_H_