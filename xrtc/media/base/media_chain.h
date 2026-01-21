#ifndef XRTCSDK_XRTC_MEDIA_BASE_MEDIA_CHAIN_H_
#define XRTCSDK_XRTC_MEDIA_BASE_MEDIA_CHAIN_H_

#include <vector>
#include <string>

#include "xrtc/xrtc.h"

namespace xrtc
{

    class InPin;
    class OutPin;

    class MediaObject
    {
    public:
        virtual ~MediaObject() {}

        virtual bool Start() = 0;
        virtual void Setup(const std::string & /*json_config*/) {} // 设置个性化的信息，默认实现，需要安装重写
        virtual void Stop() = 0;
        virtual void OnNewMediaFrame(std::shared_ptr<MediaFrame>) {}
        virtual std::vector<InPin *> GetAllInPins() = 0;   // 获取到所有的InPin  ，这样才能把两个MediaObject链接起来
        virtual std::vector<OutPin *> GetAllOutPins() = 0; // 获取到所有的OutPin
    };

    class XRTC_API MediaChain // 定义一个链条类
    {
    public:
        MediaChain() = default;
        virtual ~MediaChain() = default;

        virtual void Start() = 0;
        virtual void Stop() = 0;
        virtual void Destroy() = 0;
        virtual void OnChainSuccess() {}                        // 返回链条上的成功
        virtual void OnChainFailed(MediaObject *, XRTCError) {} // 返回链条上所有的报错

    protected:
        void AddMediaObject(MediaObject *obj); // 管理MediaObject
        bool ConnectMediaObject(MediaObject *from, MediaObject *to);
        void SetupChain(const std::string &json_config);
        bool StartChain();
        void StopChain();

    private:
        std::vector<MediaObject *> media_objects_; // 定义一个集合保存所有的处理节点
    };

} // namespace xrtc

#endif // XRTCSDK_XRTC_MEDIA_BASE_MEDIA_CHAIN_H_