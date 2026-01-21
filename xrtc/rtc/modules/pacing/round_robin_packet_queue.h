#ifndef XRTCSDK_XRTC_RTC_MODULES_PACING_ROUND_ROBIN_PACKET_QUEUE_H_
#define XRTCSDK_XRTC_RTC_MODULES_PACING_ROUND_ROBIN_PACKET_QUEUE_H_

#include <queue>
#include <map>
#include <unordered_map>

#include <api/units/timestamp.h>
#include <api/units/data_size.h>

#include "xrtc/rtc/modules/rtp_rtcp/rtp_packet_to_send.h"

namespace xrtc
{

    class RoundRobinPacketQueue // 优先级队列的结构
    {
    public:
        RoundRobinPacketQueue(webrtc::Timestamp start_time);
        ~RoundRobinPacketQueue();

        void Push(int priority,
                  webrtc::Timestamp enqueue_time,
                  uint64_t enqueue_order,
                  std::unique_ptr<RtpPacketToSend> packet); // 入队列
        std::unique_ptr<RtpPacketToSend> Pop();             // 出队列

        bool Empty() const;
        webrtc::DataSize Size() const { return size_; } // 计算队列正在排队的字节数是多少
        size_t SizePackets() const { return size_packets_; }
        void UpdateQueueTime(webrtc::Timestamp now); // 更新队列排队时间
        webrtc::TimeDelta AverageQueueTime() const;  // 计算队列平均排队时间

    private:
        struct QueuedPacket // 元素存放的数据结构
        {
        public:
            QueuedPacket(int priority,
                         webrtc::Timestamp enqueue_time,
                         uint64_t enqueue_order,
                         std::unique_ptr<RtpPacketToSend> packet);
            ~QueuedPacket();

            bool operator<(const QueuedPacket &other) const // 定义std::priority_queue<QueuedPacket>的排序规则
            {
                if (priority_ != other.priority_)
                {
                    return priority_ > other.priority_; // 值越大优先级越小
                }

                // 如果优先级相同，先到的包优先级高
                return enqueue_order_ > other.enqueue_order_;
            }

            int Priority() const { return priority_; }
            uint32_t Ssrc() const { return owned_packet_->ssrc(); }
            webrtc::Timestamp EnqueueTime() const { return enqueue_time_; }
            RtpPacketToSend *rtp_packet() const
            {
                return owned_packet_;
            }

        private:
            int priority_;                   // RTP包的优先级
            webrtc::Timestamp enqueue_time_; // RTP包入队列时间
            uint64_t enqueue_order_;         // RTP包入队列的顺序
            RtpPacketToSend *owned_packet_;
        };

        struct StreamPrioKey // 保存不同stream的优先级
        {
            StreamPrioKey(int priority, webrtc::DataSize size) : priority(priority), size(size) {}

            bool operator<(const StreamPrioKey &other) const
            {
                if (priority != other.priority) // 优先级不想等的话，数值小的排在前面
                {
                    return priority < other.priority;
                }

                return size < other.size; // 优先级相同，比较累计发送的字节数
            }

            int priority;          // stream里面RTP数据包的最大优先级
            webrtc::DataSize size; // stream累计发送的字节数
        };

        struct Stream
        {
            Stream();
            ~Stream();

            webrtc::DataSize size; // 累计发送的字节数
            uint32_t ssrc;
            std::priority_queue<QueuedPacket> packet_queue;               // 优先级队列
            std::multimap<StreamPrioKey, uint32_t>::iterator priority_it; // 代表当前stream成员优先级位置在哪里
        };

    private:
        void Push(const QueuedPacket &packet); // 重载push
        Stream *GetHighestPriorityStream();
        webrtc::DataSize PacketSize(const QueuedPacket &queued_packet);

    private:
        size_t size_packets_ = 0;   // 记录packet的个数
        webrtc::DataSize max_size_; // 保存累计发送字节数最大的那个流发送的字节数
        webrtc::DataSize size_ = webrtc::DataSize::Zero();
        std::unordered_map<uint32_t, Stream> streams_; // 保存所有流的成员，unordered_map排序性能更好
        // 按照StreamPrioKey从小到到进行排序
        std::multimap<StreamPrioKey, uint32_t> stream_priorities_;     // 保存所有stream的优先级，multimap的好处是key可以重复，因为优先级相同
        webrtc::Timestamp last_time_updated_;                          // 队列最后一次跟新的时间
        webrtc::TimeDelta queue_time_sum_ = webrtc::TimeDelta::Zero(); // 排队的总时间
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_PACING_ROUND_ROBIN_PACKET_QUEUE_H_