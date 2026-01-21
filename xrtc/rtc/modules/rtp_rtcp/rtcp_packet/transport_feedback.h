#ifndef XRTCSDK_XRTC_MODULES_RTP_RTCP_PACKET_TRANSPORT_FEEDBACK_H_
#define XRTCSDK_XRTC_MODULES_RTP_RTCP_PACKET_TRANSPORT_FEEDBACK_H_
#include <vector>
#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet/rtpfb.h"
#include "xrtc/rtc/modules/rtp_rtcp/rtcp_packet/common_header.h"
namespace xrtc
{
	namespace rtcp
	{

		class TransportFeedback : public Rtpfb
		{
		public:
			class ReceivePacket { //表示rtp包的接收状态
			public:
				ReceivePacket(uint16_t sequence_number, int64_t time_ticks) :
					sequence_number_(sequence_number),
					time_ticks_(time_ticks),
					recvived(true) {
				}

				ReceivePacket(uint16_t sequence_number) :
					sequence_number_(sequence_number),
					recvived(false) {
				}

			private:
				uint16_t sequence_number_; //序列号
				int64_t time_ticks_ = 0; //包抵达的时间
				bool recvived; //表示包是否收到
			};
			static const uint8_t kFeedbackMessageType = 15; // 表示Feedback

			bool Parse(const rtcp::CommonHeader& packet);

			size_t BlockLength() const override; // 这两个方法主要用于接收端穿件TransportFeedback

			bool Create(uint8_t* packet,
				size_t* index,
				size_t max_length,
				PacketReadyCallback callback) const override;

		private:
			class LastChunk
			{ //解析chunk数据，到底走的是行程长度编码还是状态矢量编码

			public:
				void Decode(uint16_t chunk, size_t max_size);//数据块解码
				void AppendTo(std::vector<uint8_t>* deltas);
				void Clear();

			private:
				static const size_t kRunLengthCapacity = 0x1fff;
				static const size_t kOneBitCapacity = 14;
				static const size_t kTwoBitCapacity = 7;
				static const size_t kVectorCapacity = kOneBitCapacity;
				static const size_t kLarge = 2;

				void DecodeRunLength(uint16_t chunk,size_t max_size);
				void DecodeOneBit(uint16_t chunk,size_t max_size);
				void DecodeTwoBit(uint16_t chunk,size_t max_size);
			private:
				uint8_t delta_sizes_[kVectorCapacity]; //保存解析后的数据
				size_t size_ = 0; //包含RTP的个数
				bool all_same_ = false; //标记所有状态是不是一致
				bool has_large_delta_ = false; //标记是不是间隔比较大的包
			};

			void Clear(); //对成员变量做重新初始化

		private:
			uint16_t base_seq_no_ = 0; //基准序列号
			int32_t base_time_ticks_ = 0; //基准时间
			uint8_t feedback_seq_ = 0; //feedback序列号
			LastChunk last_chunk_;
			//存放所有的数据包,包含没有收到的数据包
			std::vector<ReceivePacket> all_packets_;
			//存放收到的数据包
			std::vector<ReceivePacket> received_packets_;
			//是否需要存放没有到的数据包
			bool include_lost_ = true;
			bool include_timestamps = true; //是否包含时间信息
			size_t size_bytes_ = 0; //记录rtcp包总的字节数
		};

	} // namespace rtcp
} // namespace xrtc

#endif // XRTCSDK_XRTC_MODULES_RTP_RTCP_PACKET_TRANSPORT_FEEDBACK_H_