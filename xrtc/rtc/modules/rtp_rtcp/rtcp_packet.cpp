#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet.h"

namespace xrtc
{
    namespace rtcp
    {

        void RtcpPacket::CreateHeader(size_t count_or_fmt,
                                      uint8_t packet_type,
                                      uint16_t block_length,
                                      uint8_t *buffer,
                                      size_t *pos)
        {
            CreateHeader(count_or_fmt, packet_type, block_length, false, buffer, pos);
        }

        void RtcpPacket::CreateHeader(size_t count_or_fmt,
                                      uint8_t packet_type,
                                      uint16_t block_length,
                                      bool padding,
                                      uint8_t *buffer,
                                      size_t *pos)
        {
            const uint8_t kVersionBits = 2 << 6; // 版本信息
            uint8_t padding_bit = padding ? (1 << 5) : 0;
            buffer[*pos + 0] = kVersionBits | padding_bit |
                               static_cast<uint8_t>(count_or_fmt); // 写入第一个字节
            buffer[*pos + 1] = packet_type;                        // 写入包的类型
            buffer[*pos + 2] = (block_length >> 8) & 0xFF;         // 写入长度
            buffer[*pos + 3] = block_length & 0xFF;
            *pos += kHeaderSize; // 位置偏移
        }

        bool RtcpPacket::OnBufferFull(uint8_t *packet, // packet是一个聚合包，里面包含了多个RTCP包，有可能已经超过了容量
                                      size_t *index,
                                      PacketReadyCallback callback) const
        {
            if (*index == 0)
            {
                // 第一个需要复合的包，已经容量不足，此种情况是无法打包的
                return false;
            }

            // 如果不是第一个包，第二个包容量不足，先将已经复合的包回调给上层，同时我们需要新启用一个复合包
            callback(rtc::ArrayView<const uint8_t>(packet, *index));
            // 启用一个新的复合包
            *index = 0;
            return true;
        }

        size_t RtcpPacket::HeaderLength() const // 计算的是RTCP包的长度-1（包含头部和填充大小），单位是32bit
        {
            return (BlockLength() - kHeaderSize) / 4;
        }

    } // namespace rtcp
} // namespace xrtc