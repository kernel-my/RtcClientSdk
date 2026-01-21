#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_RECEIVER_REPORT_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_RECEIVER_REPORT_H_

#include <vector>

#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet.h"
#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet/report_block.h"
#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet/common_header.h"

namespace xrtc
{
    namespace rtcp
    {

        class ReceiverReport : public RtcpPacket // ReceiverReport解析RR包的类
        {
        public:
            static const uint8_t kPacketType = 201; // RR包的类型

            ReceiverReport() = default;
            ~ReceiverReport() override = default;

            size_t BlockLength() const override;

            bool Create(uint8_t *packet,
                        size_t *index,
                        size_t max_length,
                        PacketReadyCallback callback) const override;

            bool Parse(const CommonHeader &packet); // CommonHeader &packet前面已经解析了RTCP的头部，这里把解析的结果传递下来

            const std::vector<ReportBlock> &report_blocks() const
            {
                return report_blocks_;
            }

        private:
            static const size_t kRrBaseLength = 4;
            std::vector<ReportBlock> report_blocks_; // 保存report block
        };

    } // namespace rtcp
} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTCP_PACKET_RECEIVER_REPORT_H_