#ifndef XRTCSDK_XRTC_RTC_MODULES_PACING_INTERVAL_BUDGET_H_
#define XRTCSDK_XRTC_RTC_MODULES_PACING_INTERVAL_BUDGET_H_

#include <stdint.h>

namespace xrtc
{

    class IntervalBudget // 数据包发送预算功能
    {
    public:
        IntervalBudget(int initial_target_bitrate_kbps,
                       bool can_build_up_underuse = false);
        ~IntervalBudget();

        void set_target_bitrate_kbps(int target_bitrate_kbps); // 动态设置目标码率
        void IncreaseBudget(int64_t elapsed_time);             // 增加预算
        void UseBudget(size_t bytes);                          // 消耗预算
        size_t bytes_remaining();                              // 这个预算里面还剩余多少字节数

    private:
        int target_bitrate_kbps_;
        int64_t max_bytes_in_budget_; // 预算最大的值
        int64_t bytes_remaining_;     // 剩余的字节数
        bool can_build_up_underuse_;  // 上一轮剩余的预算，在后续的时间片能否继续被使用
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_PACING_INTERVAL_BUDGET_H_