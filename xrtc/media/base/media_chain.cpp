#include "xrtc/media/base/media_chain.h"

#include "xrtc/media/base/in_pin.h"
#include "xrtc/media/base/out_pin.h"

namespace xrtc
{

    void MediaChain::AddMediaObject(MediaObject *obj)
    {
        media_objects_.push_back(obj);
    }

    bool MediaChain::ConnectMediaObject(MediaObject *from, MediaObject *to) // 链接两个MediaObject
    {
        if (!from || !to)
        {
            return false;
        }

        std::vector<OutPin *> out_pins = from->GetAllOutPins();
        std::vector<InPin *> in_pins = to->GetAllInPins();
        for (auto out_pin : out_pins) // 去out_pin的集合里链接in_pin，至少链接一个in_pin
        {
            bool has_connected = false; // 至少有一个链接成功
            for (auto in_pin : in_pins)
            {
                if (out_pin->ConnectTo(in_pin))
                {
                    has_connected = true;
                    break;
                }
            }

            if (!has_connected)
            {
                return false; // 一个都没链接成功直接返回false
            }
        }

        return true;
    }

    void MediaChain::SetupChain(const std::string &json_config)
    {
        for (auto obj : media_objects_)
        {
            obj->Setup(json_config);
        }
    }

    bool MediaChain::StartChain() // 启动链条上所有MediaObject的start方法
    {
        for (auto obj : media_objects_)
        {
            if (!obj->Start()) // 都返回true才算启动成功
            {
                return false;
            }
        }
        return true;
    }

    void MediaChain::StopChain() // 启动链条上所有MediaObject的Stop方法
    {
        for (auto obj : media_objects_)
        {
            obj->Stop();
        }
    }

} // namespace xrtc