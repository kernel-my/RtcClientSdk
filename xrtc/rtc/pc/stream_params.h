#ifndef XRTCSDK_XRTC_RTC_PC_STREAM_PARAMS_H_
#define XRTCSDK_XRTC_RTC_PC_STREAM_PARAMS_H_

#include <string>
#include <vector>

namespace xrtc
{

    struct SsrcGroup
    {
        std::string semantics; // 分组的意义
        std::vector<uint32_t> ssrcs;
    };

    // a=ssrc-group:FID 4277661688 4128179557 //一个是h264ssrc 一个是rtx的ssrc
    // a=ssrc:4277661688 cname:asmN76BS9IZMd3O6
    // a=ssrc:4277661688 msid:HCj72859UNb52SZLC36JZO1xGu8MlbbioEZc 6d285605-17e7-494e-
    // 9323-1aae263c83ed
    // a=ssrc:4277661688 mslabel:HCj72859UNb52SZLC36JZO1xGu8MlbbioEZc
    // a=ssrc:4277661688 label:6d285605-17e7-494e-9323-1aae263c83ed

    struct StreamParams
    {
        std::string id;
        std::string stream_id;
        std::string cname;
        std::vector<uint32_t> ssrcs;
        std::vector<SsrcGroup> ssrc_groups;
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_PC_STREAM_PARAMS_H_