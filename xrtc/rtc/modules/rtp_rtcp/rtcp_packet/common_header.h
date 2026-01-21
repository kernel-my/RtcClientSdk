#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_COMMON_HEADER_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_COMMON_HEADER_H_

#include <stdint.h>

namespace xrtc
{
    namespace rtcp
    {

        class CommonHeader // 解析rtcp头部的通用类
        {
        public:
            static const size_t kHeaderSizeBytes = 4;

            CommonHeader();
            ~CommonHeader();

            bool Parse(const uint8_t *buffer, size_t len);
            // 因为是复合包，返回下一个RTCP包的地址
            const uint8_t *NextPacket() const
            {
                return payload_ + padding_size_ + payload_size_;
            }

            uint8_t packet_type() const { return packet_type_; }
            uint8_t count() const { return count_or_fmt_; }
            uint8_t fmt() const { return count_or_fmt_; }
            uint32_t payload_size() const { return payload_size_; }
            const uint8_t *payload() const { return payload_; }

        private:
            uint8_t count_or_fmt_ = 0;         // fmt这里面记录了report block的个数
            uint8_t packet_type_ = 0;          // pt
            uint32_t padding_size_ = 0;        // 填充的大小
            uint32_t payload_size_ = 0;        // 负载的长度不包含头部
            const uint8_t *payload_ = nullptr; // 负载
        };

    } // namespace rtcp
} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_COMMON_HEADER_H_