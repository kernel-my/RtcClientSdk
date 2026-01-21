#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H264_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H264_H_

#include <vector>
#include <deque> //双端队列
#include <queue>

#include <api/array_view.h>

#include "xrtc/rtc/modules/rtp_rtcp/rtp_format.h"

namespace xrtc
{

    struct NaluIndex // NALU头部有两种起始码00 00 00 01 和 00 00 01
    {
        size_t start_offset;         // NALU的起始位置，包含起始码
        size_t payload_start_offset; // NALU负载的起始位置
        size_t payload_size;         // NALU负载大小
    };

    enum NaluType : uint8_t
    {
        kSlice = 1, // P帧
        kIdr = 5,
        kSei = 6,
        kSps = 7,
        kPps = 8,
        kStapA = 24,
        kFuA = 28,
    };

    class RtpPacketizerH264 : public RtpPacketizer // 创建h264 rtp打包对象
    {
    public:
        RtpPacketizerH264(rtc::ArrayView<const uint8_t> payload,
                          const RtpPacketizer::Config &config);
        ~RtpPacketizerH264() override = default;

        size_t NumPackets() override;                          // 打包的个数
        bool NextPacket(RtpPacketToSend *rtp_packet) override; // 不断获取打包后的数据

    private:
        struct PacketUnit // 把一个比较大NALU，进行分片，定义分包结构
        {
            PacketUnit(rtc::ArrayView<const uint8_t> source_fragment,
                       bool first_fragment,
                       bool last_fragment,
                       bool aggregated,
                       uint8_t header) : source_fragment(source_fragment),
                                         first_fragment(first_fragment),
                                         last_fragment(last_fragment),
                                         aggregated(aggregated),
                                         header(header) {}

            rtc::ArrayView<const uint8_t> source_fragment; // 原始的NALU数据，一个source_fragment就代表一个NALU的信息
            bool first_fragment;
            bool last_fragment;
            bool aggregated; // 是否是聚合包
            uint8_t header;  // NALU头部
        };

        std::vector<NaluIndex> FindNaluIndices(const uint8_t *buffer,
                                               size_t buffer_size);
        bool GeneratePackets();
        bool PacketizeFuA(size_t fragment_index);
        size_t PacketizeStapA(size_t fragment_index);
        void NextAggregatedPacket(RtpPacketToSend *rtp_packet);
        void NextFragmentPacket(RtpPacketToSend *rtp_packet);

    private:
        RtpPacketizer::Config config_;
        std::deque<rtc::ArrayView<const uint8_t>> input_fragments_; // 双端队列，两端都可以添加和删除
        std::queue<PacketUnit> packets_;
        size_t num_packets_left_ = 0; // 一个 buffer最终输出多少个rtp包
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_FORMAT_H264_H_