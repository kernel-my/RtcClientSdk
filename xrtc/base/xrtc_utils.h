#ifndef XRTCSDK_XRTC_BASE_XRTC_UTILS_H_
#define XRTCSDK_XRTC_BASE_XRTC_UTILS_H_

#include <string>
#include <map>

namespace xrtc
{

    // xrtc://www.str2num.com/push?uid=xxx&streamName=xxx
    bool ParseUrl(const std::string &url,                              // 解析url
                  std::string &protocol,                               // 协议
                  std::string &host,                                   // 域名
                  std::string &action,                                 // 动作
                  std::map<std::string, std::string> &request_params); // 请求参数

} // namespace xrtc

#endif // XRTCSDK_XRTC_BASE_XRTC_UTILS_H_