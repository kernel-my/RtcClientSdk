#include "xrtc/rtc/modules/rtp_rtcp/rtp_format_h264.h"

#include <modules/rtp_rtcp/source/byte_io.h>

#include "xrtc/rtc/modules/rtp_rtcp/rtp_packet_to_send.h"

namespace xrtc
{

    const size_t kNaluShortStartSequenceSize = 3;
    const size_t kFuAHeaderSize = 2;
    const size_t kNaluHeaderSize = 1;
    const size_t kLengthFieldSize = 2;

    // NAL头部的bit mask
    enum NalDef : uint8_t
    {
        kFBit = 0x80,
        kNriMask = 0x60,
        kTypeMask = 0x1F, // NALU的类型
    };

    // FU-Header bit mask
    enum FuDef : uint8_t
    {
        kSBit = 0x80,
        kEBit = 0x40,
        kRBit = 0x20,
    };

    RtpPacketizerH264::RtpPacketizerH264(
        rtc::ArrayView<const uint8_t> payload, // 编码后的负载数据
        const RtpPacketizer::Config &config) : config_(config)
    {
        for (const auto &nalu : FindNaluIndices(payload.data(), payload.size())) // nalu保存了负载的起始位置和大小
        {
            input_fragments_.push_back(payload.subview(nalu.payload_start_offset, nalu.payload_size)); // input_fragments_保存了每个buffer所有解析出来的NALU片段
        }

        if (!GeneratePackets())
        {
            num_packets_left_ = 0;
            while (!packets_.empty()) // 清空队列
            {
                packets_.pop();
            }
        }
    }

    size_t RtpPacketizerH264::NumPackets()
    {
        return num_packets_left_;
    }

    bool RtpPacketizerH264::NextPacket(RtpPacketToSend *rtp_packet) // 打包成rtp包发送
    {
        if (packets_.empty())
        {
            return false;
        }

        PacketUnit *packet = &packets_.front();              // 从对头拿到PacketUnit
        if (packet->first_fragment && packet->last_fragment) // 单个NALU包
        {

            // 把NALU的内容拷贝到RtpPacketToSend
            size_t packet_size = packet->source_fragment.size();
            uint8_t *buffer = rtp_packet->AllocatePayload(packet_size);
            memcpy(buffer, packet->source_fragment.data(), packet_size);
            packets_.pop();
            input_fragments_.pop_front();
        }
        else if (packet->aggregated) // 聚合包
        {
            // STAP-A
            NextAggregatedPacket(rtp_packet);
        }
        else // 分片包
        {
            // FU-A
            NextFragmentPacket(rtp_packet);
        }

        --num_packets_left_; // 总数减1
        rtp_packet->SetMarker(packets_.empty());

        return true;
    }

    std::vector<NaluIndex> RtpPacketizerH264::FindNaluIndices(const uint8_t *buffer,
                                                              size_t buffer_size)
    {
        // 起始码有3个或者4个字节
        std::vector<NaluIndex> sequences;
        if (buffer_size < kNaluShortStartSequenceSize)
        {
            return sequences;
        }

        size_t end = buffer_size - kNaluShortStartSequenceSize; // 减去头部的3个字节，才是最后索引位置
        for (size_t i = 0; i < end;)
        {
            // 查找NALU的起始码
            if (buffer[i + 2] > 1) // 不可能构成起始码，也不可能构成一个新的NALU的结构
            {
                i += 3; // 跳过3个字节的长度再去查找
            }
            else if (buffer[i + 2] == 1) // 这个是考虑00 00 01的起始码
            {
                if (buffer[i] == 0 && buffer[i + 1] == 0) // 判断前俩位置是不是00 00
                {
                    // 找到了一个起始码
                    NaluIndex index = {i, i + 3, 0}; // 现在还不知道负载的大小，什么时候知道负载的大小，需要找到下一个起始码
                    // 是否是4字节的起始码
                    if (index.start_offset > 0 && buffer[index.start_offset - 1] == 0) // 判断00 00 00 01第四个字节是不是1
                    {
                        --index.start_offset;
                    }

                    auto it = sequences.rbegin(); // 反向遍历，找到最后一个位置，计算前一个NALU的大小
                    if (it != sequences.rend())   // 也就是end不等于start
                    {
                        // 00 00 00 01 ........    00 00 01 ......  00 00 00 01 ..........
                        //              15                   80                     30
                        // [{0,4,15},                 {19,22,80},          {108,112,30}]
                        // 也就是后一个位置的起始码，减去前一个NALU负载的起始位置，就是前一个负载的大小
                        it->payload_size = index.start_offset - it->payload_start_offset;
                    }

                    sequences.push_back(index); // 把索引位置添加到集合
                }

                i += 3;
            }
            else if (buffer[i + 2] == 0) // 这个是考虑00 00 00 01的起始码
            {
                i += 1;
            }
        }

        // 计算最后一个NALU的payload size
        auto it = sequences.rbegin();
        if (it != sequences.rend())
        {
            it->payload_size = buffer_size - it->payload_start_offset; // 最后的buffer的大小，减去负载的起始位置
        }

        return sequences;
    }

    bool RtpPacketizerH264::GeneratePackets() // 产生打包的packet，这里可以传入参数来区别交错模式，非交错模式，这里默认非交错模式
    {
        // 遍历从buffer当中提取的NALU
        for (size_t i = 0; i < input_fragments_.size();)
        {
            size_t fragment_len = input_fragments_[i].size();
            // 首先获取该NALU容纳负载的最大容量
            size_t single_packet_capacity = config_.limits.max_payload_len; // 单包最大容量
            if (input_fragments_.size() == 1)                               // 只有一个NALU的情况
            {
                single_packet_capacity -= config_.limits.single_packet_reduction_len; // 单个包需要减去额外的容量
            }
            else if (i == 0) // 多个NALU的情况
            {                // 第一个包
                single_packet_capacity -= config_.limits.first_packet_reduction_len;
            }
            else if (i + 1 == input_fragments_.size())
            { // 最后一个包
                single_packet_capacity -= config_.limits.last_packet_reduction_len;
            }

            if (fragment_len > single_packet_capacity)
            { // 分片打包
                if (!PacketizeFuA(i))
                {
                    return false;
                }
                ++i;
            }
            else
            {
                i = PacketizeStapA(i); // 一种是单个NALU，另一种是聚合多个NALU，返回的是下一个NALU的索引
            }
        }
        return true;
    }

    // 分片打包，相当于是把一个NALU分成多个rtp包发送
    bool RtpPacketizerH264::PacketizeFuA(size_t fragment_index)
    {
        rtc::ArrayView<const uint8_t> fragment = input_fragments_[fragment_index]; // 拿到NALU
        PayloadLimits limits = config_.limits;
        // 预留FU-A头部的空间
        limits.max_payload_len -= kFuAHeaderSize; // 聚合包有两个字节的长度
        // 如果是多个NALU
        if (input_fragments_.size() != 1)
        {
            if (fragment_index == input_fragments_.size() - 1) // 索引是最后一个NALU
            {
                // 这里面只会包含中间的包和最后一个包
                limits.single_packet_reduction_len = limits.last_packet_reduction_len;
            }
            else if (fragment_index == 0)
            {
                // 这里面只包含第一个包和中间包
                limits.single_packet_reduction_len = limits.first_packet_reduction_len;
            }
            else
            {
                // 只包含中间包
                limits.single_packet_reduction_len = 0; // 中间包是没有额外的空间新增的
            }
        }

        // 第一个包和最后一个包额外增加空间的变化
        if (fragment_index != 0)
        {
            // 第一个包不可能包含在这个NALU
            limits.first_packet_reduction_len = 0;
        }

        if (fragment_index != input_fragments_.size() - 1)
        {
            // 最后一个包不可能出现在这个NALU
            limits.last_packet_reduction_len = 0;
        }

        size_t payload_left = fragment.size() - kNaluHeaderSize;
        // 负载的起始偏移量
        size_t offset = kNaluHeaderSize;
        // 将负载大小分割成大体相同的几个部分
        std::vector<int> payload_sizes = SplitAboutEqual(payload_left, limits);
        if (payload_sizes.empty())
        {
            return false;
        }

        // 构造PacketUnit
        for (size_t i = 0; i < payload_sizes.size(); ++i)
        {
            size_t packet_length = payload_sizes[i];
            packets_.push(PacketUnit(
                fragment.subview(offset, packet_length), // 分组的内容
                i == 0,                                  // 第一个fragment
                i == payload_sizes.size() - 1,           // 最后一个fragment
                false, fragment[0]));

            offset += packet_length;
        }

        num_packets_left_ += payload_sizes.size();

        return true;
    }

    size_t RtpPacketizerH264::PacketizeStapA(size_t fragment_index) // 聚合多个NALU单元
    {
        size_t payload_size_left = config_.limits.max_payload_len;
        if (input_fragments_.size() == 1)
        {
            payload_size_left -= config_.limits.single_packet_reduction_len;
        }
        else if (fragment_index == 0)
        {
            // 第一个包
            payload_size_left -= config_.limits.first_packet_reduction_len;
        }

        // 减去额外的，剩下的才是留给NALU负载的
        int aggregated_fragment = 0; // 当前聚合的个数
        int fragment_header_length = 0;
        rtc::ArrayView<const uint8_t> fragment = input_fragments_[fragment_index]; // 拿到NALU的内容
        ++num_packets_left_;

        // numba表达式，计算下一个需要聚合包需要的长度
        auto payload_size_needed = [&]
        {
            size_t fragment_size = fragment.size() + fragment_header_length;
            if (input_fragments_.size() == 1) // 只有一盒NALU
            {
                return fragment_size;
            }

            if (fragment_index == input_fragments_.size() - 1) // 最后一个NALU
            {
                return fragment_size + config_.limits.last_packet_reduction_len;
            }

            return fragment_size;
        };

        while (payload_size_left >= payload_size_needed()) // 开始聚合NALU，只要剩余容量足够容纳新的NALU的长度
        {
            packets_.push(PacketUnit(
                fragment,
                aggregated_fragment == 0, // 如果等于0,是第一个分片
                false,
                true,
                fragment[0]));
            payload_size_left -= fragment.size(); // 修改容量的大小
            payload_size_left -= fragment_header_length;

            // 剩下的每个NALU都会多出头部的长度，也就是2个字节
            fragment_header_length = kLengthFieldSize;
            if (0 == aggregated_fragment) // 第二包进来需要执行的动作
            {
                fragment_header_length += (kNaluHeaderSize + kLengthFieldSize); // 加上STAP—A特定的头部和第一个head size的长度
            }

            ++aggregated_fragment;

            // 继续聚合下一个包
            ++fragment_index;
            if (fragment_index == input_fragments_.size())
            {
                break;
            }

            fragment = input_fragments_[fragment_index];
        }

        packets_.back().last_fragment = true; // 最后一个包要把标志位设置成true

        return fragment_index; // 如果长度不满足，返回这个索引给后面的结构使用
    }

    void RtpPacketizerH264::NextAggregatedPacket(RtpPacketToSend *rtp_packet) // 聚合打包
    {
        size_t rtp_packet_capacity = rtp_packet->FreeCapacity();
        uint8_t *buffer = rtp_packet->AllocatePayload(rtp_packet_capacity); // 分配最大的空间
        PacketUnit *packet = &packets_.front();
        // 写入STAP-A header
        buffer[0] = (packet->header & (kFBit | kNriMask)) | NaluType::kStapA; //(packet->header & (kFBit | kNriMask))先提取原来的三位
        size_t index = kNaluHeaderSize;
        bool is_last_fragment = packet->last_fragment; // 标记最后一个fragment
        // 写入NALU
        while (packet->aggregated)
        {
            rtc::ArrayView<const uint8_t> fragment = packet->source_fragment; // 获得原始的分配内容
            // 写入NALU length field
            webrtc::ByteWriter<uint16_t>::WriteBigEndian(&buffer[index], (uint16_t)fragment.size()); // NALU size写入
            index += kLengthFieldSize;
            // 写入NALU
            memcpy(&buffer[index], fragment.data(), fragment.size());
            index += fragment.size();
            packets_.pop();
            input_fragments_.pop_front();
            if (is_last_fragment)
            {
                break;
            }

            packet = &packets_.front();
            is_last_fragment = packet->last_fragment;
        }

        rtp_packet->SetPayloadSize(index); // index标记了最终的写入位置
    }

    void RtpPacketizerH264::NextFragmentPacket(RtpPacketToSend *rtp_packet) // 分片包，打包成RTP
    {
        PacketUnit *packet = &packets_.front();
        // 构造FU-Indicator
        uint8_t fu_indicator = (packet->header & (kFBit | kNriMask)) |
                               NaluType::kFuA;
        // 构造FU-Header
        uint8_t fu_header = 0;
        fu_header |= (packet->first_fragment ? kSBit : 0);
        fu_header |= (packet->last_fragment ? kEBit : 0);
        // 提取原始的NALU type
        uint8_t type = packet->header & kTypeMask;
        fu_header |= type;
        // 写入到rtp buffer
        rtc::ArrayView<const uint8_t> fragment = packet->source_fragment;
        uint8_t *buffer = rtp_packet->AllocatePayload(kFuAHeaderSize + fragment.size());
        buffer[0] = fu_indicator;
        buffer[1] = fu_header;
        memcpy(buffer + kFuAHeaderSize, fragment.data(), fragment.size());
        packets_.pop();
        if (packet->last_fragment) // input_fragments_是分成多片的，只需要在最后一片弹出
        {
            input_fragments_.pop_front();
        }
    }

} // namespace xrtc