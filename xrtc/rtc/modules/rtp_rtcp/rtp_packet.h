#ifndef XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_PACKET_H_
#define XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_PACKET_H_

#include<vector>
#include <rtc_base/copy_on_write_buffer.h>
#include "xrtc/rtc/modules/rtp_rtcp/rtp_header_extension_map.h"

namespace xrtc
{

    class RtpPacket // 代表了具体的rtp的包
    {
    public:
        RtpPacket();
        RtpPacket(const RtpHeaderExtensionMap* extensions);
        RtpPacket(const RtpHeaderExtensionMap* extensions,size_t capacity); // 构造一个多大的rtp

        uint16_t sequence_number() const { return sequence_number_; }
        uint32_t ssrc() const { return ssrc_; }
        bool marker() const { return marker_; }
        uint32_t timestamp() const { return timestamp_; }
        rtc::ArrayView<const uint8_t> payload() const
        {
            return rtc::MakeArrayView(data() + payload_offset_, payload_size_);
        }

        size_t header_size() const { return payload_offset_; }
        size_t payload_size() const { return payload_size_; }
        size_t padding_size() const { return padding_size_; }

        const uint8_t *data() const { return buffer_.cdata(); } // 返回buffer的起始地址
        size_t size()                                           // rtp packet的大小
        {
            return payload_offset_ + payload_size_ + padding_size_;
        }
        size_t capacity() { return buffer_.capacity(); }      // 返回buffer的容量
        size_t FreeCapacity() { return capacity() - size(); } // 剩余的总容量
        void Clear();

        void SetMarker(bool marker_bit);
        void SetPayloadType(uint8_t payload_type);
        void SetSequenceNumber(uint16_t seq_no);
        void SetTimestamp(uint32_t ts);
        void SetSsrc(uint32_t ssrc);
        uint8_t *SetPayloadSize(size_t bytes_size);

        uint8_t *AllocatePayload(size_t payload_size);

        uint8_t *WriteAt(size_t offset) // 返回写入的位置，这个offset指的是第几个字节
        {
            return buffer_.MutableData() + offset;
        }

        void WriteAt(size_t offset, uint8_t byte) // 在偏移量的位置写入一个值，只能写入一个字节，这个offset指的是第几个字节
        {
            buffer_.MutableData()[offset] = byte;
        }

        template<typename Extension, typename... Values> bool SetExtension(const Values&... values);

        //提前保留扩展的内存，为头部扩展保留内存空间
        template <typename Extension> bool ReserveExtension();

        rtc::ArrayView<uint8_t> AllocateExtension(RTPExtensionType type, size_t length);
    private:
        struct  ExtensionInfo //管理rtp包里面已经添加了那些扩展
        {
            ExtensionInfo(uint8_t id) :ExtensionInfo(id,0,0) {}
            ExtensionInfo(uint8_t id, size_t length, size_t offset) :
                id(id), length(length), offset(offset) {
            
            }
            uint8_t id; //扩展的ID
            size_t length; //扩展的长度
            size_t offset; //扩展在RTP头中的偏移量，不包含扩展的头部字节
        };
        rtc::ArrayView<uint8_t> AllocateRawExtension(uint8_t id, size_t length); //该方法实现头部扩展内存真正的分配
        const ExtensionInfo* FindExtension(uint8_t id);
        void PromoteToTwoByteHeaderExtension();
        uint16_t SetExtensionLengthMaybeAddZeroPadding(size_t extension_offset);

    private:
        bool marker_;              // 是否是最后一个包
        uint8_t payload_type_;     // 负载的类型
        uint16_t sequence_number_; // 序列号
        uint32_t timestamp_;       // 时间戳
        uint32_t ssrc_;
        size_t payload_offset_;         // 负载的偏移量
        size_t payload_size_;           // 负载的大小
        size_t padding_size_;           // 填充的大小

        RtpHeaderExtensionMap extensions_;//保存扩展信息

        std::vector<ExtensionInfo> extension_entries_; //记录了当前的RTP包记录了那些头部扩展
        //添加扩展的总长度
        size_t extension_size_ = 0;

        rtc::CopyOnWriteBuffer buffer_; // 表示整个rtp的内容
    };

    template<typename Extension, typename ...Values>
    inline bool RtpPacket::SetExtension(const Values & ...values)
    {
        size_t value_size = Extension::ValueSize(values...);
        auto buffer = AllocateExtension(Extension::kId,value_size);
        if (buffer.empty()) {
            return false;
        }

        return Extension::Write(buffer, values...);

    }

    template <typename Extension> bool RtpPacket::ReserveExtension() {
    
        //分配扩展的内存地址
        auto buffer = AllocateExtension(Extension::kId,Extension::kValueSizeBytes);
        if (buffer.empty()) {
            return false;
        }
        
        memset(buffer.data(),0, Extension::kValueSizeBytes);
    }

} // namespace xrtc

#endif // XRTCSDK_XRTC_RTC_MODULES_RTP_RTCP_RTP_PACKET_H_