#include "xrtc/rtc/modules/pacing/task_queue_paced_sender.h"

namespace xrtc
{

    TaskQueuePacedSender::TaskQueuePacedSender(webrtc::Clock *clock,
                                               PacingController::PacketSender *packet_sender,
                                               webrtc::TaskQueueFactory *task_queue_factory,
                                               webrtc::TimeDelta hold_back_window) : clock_(clock),
                                                                                     task_queue_(task_queue_factory->CreateTaskQueue("TaskQueuePacedSender", webrtc::TaskQueueFactory::Priority::NORMAL)), // webrtc::TaskQueueFactory::Priority::NORMAL表示调度的优先级
                                                                                     pacing_controller_(clock_, packet_sender),
                                                                                     hold_back_window_(hold_back_window)
    {
        // for test
        pacing_controller_.SetPacingBitrate(webrtc::DataRate::KilobitsPerSec(500)); // 静态设置平滑发送的码率为500k
    }

    TaskQueuePacedSender::~TaskQueuePacedSender()
    {
    }

    void TaskQueuePacedSender::EnsureStarted() // 启动PacedSender
    {
        task_queue_.PostTask([this]()
                             { MaybeProcessPackets(webrtc::Timestamp::MinusInfinity()); });
    }

    void TaskQueuePacedSender::EnqueuePacket(std::unique_ptr<RtpPacketToSend> packet)
    {
        task_queue_.PostTask([this, packet_ = std::move(packet)]() mutable
                             { pacing_controller_.EnqueuePacket(std::move(packet_)); }); // 创建TaskQueue异步线程
    }

    void TaskQueuePacedSender::MaybeProcessPackets(
        webrtc::Timestamp scheduled_process_time)
    {
        webrtc::Timestamp next_process_time = pacing_controller_.NextSendTime();
        bool is_sheculded_call = (scheduled_process_time == next_process_time_); // 传入的调度时间和计划调度的时间相等的话，就需要立刻执行
        if (is_sheculded_call)
        {
            // 当前的任务将被执行，需要重新设定下一次任务执行的时间
            next_process_time_ = webrtc::Timestamp::MinusInfinity(); // 下一次任务是未知的，所以先设置成无穷大
            // 执行数据包发送逻辑
            pacing_controller_.ProcessPackets(); // 每隔5ms调度
            next_process_time = pacing_controller_.NextSendTime();
        }

        webrtc::Timestamp now = clock_->CurrentTime();
        // 需要过多长时间之后，再次进行这个调度
        absl::optional<webrtc::TimeDelta> time_to_next_send;
        if (next_process_time_.IsMinusInfinity())
        {
            // 当前还没有设定下一次的调度任务，需要创建一个
            time_to_next_send = std::max(next_process_time - now, hold_back_window_);
        }

        if (time_to_next_send) // 设定了就启动下一次发送
        {
            next_process_time_ = next_process_time;

            task_queue_.PostDelayedTask([this, next_process_time]()
                                        { MaybeProcessPackets(next_process_time); }, time_to_next_send->ms<uint32_t>());
        }
    }

} // namespace xrtc