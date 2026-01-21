#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet/transport_feedback.h"
#include <absl/algorithm/container.h>
#include <rtc_base/logging.h>
#include <modules/rtp_rtcp/source/byte_io.h>
namespace xrtc
{
    namespace {

        const size_t kRtcpTransportFeedbackHeaderSize = 4 + 8 + 8;
        //通用的rtcp部分，8字节
        //transport_feedback头部,8字节
        //至少需要包含一个packet chunk 2字节
        const size_t kMinPayloadSizeBytes = 8 + 8 + 2;
        const size_t kChunkSizeBytes = 2;
    }
    namespace rtcp
    {
        size_t TransportFeedback::BlockLength() const
        {
            return 0;
        }
        bool TransportFeedback::Create(uint8_t* packet, size_t* index, 
            size_t max_length, PacketReadyCallback callback) const
        {
            return false;
        }

        bool TransportFeedback::Parse(const rtcp::CommonHeader& packet) {
            //检查长度是否满足最低要求
            if (packet.payload_size() < kMinPayloadSizeBytes) {
                RTC_LOG(LS_WARNING) << "Buffer is too small for a transport feedback"
                    << "packet, payload_size:" << packet.payload_size()
                    << "MinPayload_size:" << kMinPayloadSizeBytes;
                return false;
            }
            //解析RTCP通用的部分
            const uint8_t* payload = packet.payload();
            ParseCommonFeedback(payload);

            //解析transport feedback头部
            base_seq_no_ = webrtc::ByteReader<uint16_t>::ReadBigEndian(&payload[8]);
            uint16_t status_count = webrtc::ByteReader<uint16_t>::ReadBigEndian(&payload[10]);
            base_time_ticks_ = webrtc::ByteReader<int32_t, 3>::ReadBigEndian(&payload[12]);//ByteReader<uint16_t, 3>表示读取3个字节
            feedback_seq_ = payload[15];

            if (0 == status_count) { //检查是不是有packet chunk
                RTC_LOG(LS_WARNING) << "Empty transport feedback message not allow";
                return false;
            }

            Clear();//将数据块的数据清空

            //解析packet chunk
            //数据块的起始位置
            size_t index = 16; //数据块的起始位置是从第16个字节开始
            //数据块的结束位置
            size_t end_index = packet.payload_size();

            //定义一个vector来保存所有的rtp包的状态
            std::vector<uint8_t> delta_sizes; //来表示三种包的状态
            delta_sizes.reserve(status_count); //数组长度

            //读取完所有的RTP包的信息，才会结束循环
            while (delta_sizes.size() < status_count) {
                if (index + kChunkSizeBytes > end_index) { //内存溢出
                    RTC_LOG(LS_WARNING) << "Buffer overlow when parsing packet";
                    Clear();
                    return false;
                }
                
                //读取一个chunk进行处理
                int16_t chunk = webrtc::ByteReader<uint16_t>::ReadBigEndian(&payload[index]);
                //偏移指向下一个chunk
                index += kChunkSizeBytes;

                //解码chunk
                last_chunk_.Decode(chunk,status_count - delta_sizes.size());
                last_chunk_.AppendTo(&delta_sizes);
            }

            //基准的seqnumber
            uint16_t seq_no = base_seq_no_;

            //累加delta_sizes里的所有数据
            //0,RTP包没有收到，就没有对应的recv_delta
            //1，RTP包收到了，数据包间隔比较小，recv_delta使用1字节来表示时间
            //2，RTP包收到了，数据包间隔比较大，recv_delta使用2字节来表示时间
            size_t recv_delta_size = absl::c_accumulate(delta_sizes,0);

            if (end_index >= index + recv_delta_size) { //表示存在recv_delta数据块
                for (size_t delta_size : delta_sizes) {
                    if (index + delta_size > end_index) { //buffer溢出
                        RTC_LOG(LS_WARNING) << "Buffer overflow when parsing packet";
                        Clear();
                        return false;
                    }

                    switch (delta_size) {
                    case 0:
                        if (include_lost_) {
                            all_packets_.emplace_back(seq_no);
                        }
                        break;
                    case 1: { //一个字节表示扩展信息
                        int16_t delta = payload[index];
                        received_packets_.emplace_back(seq_no, delta);
                        if (include_lost_) {
                            all_packets_.emplace_back(seq_no, delta);
                        }
                        index += delta_size;
                        break;
                    }
                    case 2: //两个字节表示扩展信息
                    {
                        int16_t delta = webrtc::ByteReader<int16_t>::ReadBigEndian(&payload[index]);
                        received_packets_.emplace_back(seq_no, delta);
                        if (include_lost_) {
                            all_packets_.emplace_back(seq_no, delta);
                        }
                        index += delta_size;
                        break;
                    }
                    case 3:
                        RTC_LOG(LS_WARNING) << "invalid delta size for seq_no:" << seq_no;
                        Clear();
                        return false;
                    default:
                        break;
                    
                    }

                    ++seq_no;
                }
            }
            else { //不存在recv_delta数据块
                include_timestamps = false;
                for (size_t delta_size : delta_sizes) {
                    if (delta_size > 0) {
                        received_packets_.emplace_back(seq_no,0);
                    }
                    if (include_lost_) {
                        if (delta_size > 0) {
                            //数据包收到了，但是不包含时间信息
                            all_packets_.emplace_back(seq_no,0);
                        }
                        else {
                            //数据包没有收到
                            all_packets_.emplace_back(seq_no);
                        }
                    }

                    ++seq_no;
                }
            }

            size_bytes_ = RtcpPacket::kHeaderSize + index;
            return true;
        }

        void TransportFeedback::Clear() {
        
            last_chunk_.Clear();
            all_packets_.clear();
            received_packets_.clear();
            size_bytes_ = kRtcpTransportFeedbackHeaderSize;
        }

        void TransportFeedback::LastChunk::Decode(uint16_t chunk, size_t max_size)
        {
            //识别到底是行程长度还是状态矢量编码
            if (0 == (chunk & 0x8000)) { //run length编码块
                DecodeRunLength(chunk,max_size);
            }
            else if(0 == (chunk & 0x4000)) //1bit状态矢量编码块
            {
                DecodeOneBit(chunk,max_size);
            }
            else { //2bit状态矢量编码块
                DecodeTwoBit(chunk,max_size);
            }

        }
        void TransportFeedback::LastChunk::AppendTo(std::vector<uint8_t>* deltas)
        {
            if (all_same_) {
                deltas->insert(deltas->end(),size_,delta_sizes_[0]);
            }
            else {
                deltas->insert(deltas->end(),delta_sizes_,delta_sizes_ + size_);
            }
        }

        void TransportFeedback::LastChunk::Clear() {
            
            size_ = 0;
            all_same_ = true;
            has_large_delta_ = false;
        
        }

        void TransportFeedback::LastChunk::DecodeRunLength(uint16_t chunk, size_t max_size)
        {
            size_ = std::min<size_t>(chunk & 0x1FFF, max_size);
            all_same_ = true;
            //rtp包的状态值
            uint8_t delta_size = (chunk >> 13) & 0x3; //判断是不是包含数据包间隔比较大的数
            has_large_delta_ = (delta_size > kLarge);
            delta_sizes_[0] = delta_size;
        }
        void TransportFeedback::LastChunk::DecodeOneBit(uint16_t chunk, size_t max_size)
        {
            size_ = std::min<uint16_t>(kOneBitCapacity,max_size);
            all_same_ = false;
            has_large_delta_ = false;

            for (size_t i = 0; i < size_; ++i)
            { 
                //通过移动chunk，来获得对应位置的rtp包状态
                delta_sizes_[i] = (chunk >> (kOneBitCapacity - 1 - i)) & 0x01;
            }
        }
        void TransportFeedback::LastChunk::DecodeTwoBit(uint16_t chunk, size_t max_size)
        {
            size_ = std::min<uint16_t>(kTwoBitCapacity, max_size);
            all_same_ = false;
            has_large_delta_ = true;

            for (size_t i = 0; i < size_; ++i)
            {
                //通过移动chunk，来获得对应位置的rtp包状态
                delta_sizes_[i] = (chunk >> (2 * (kTwoBitCapacity - 1 - i))) & 0x03;
            }
        }
    } // namespace rtcp
} // namespace xrtc