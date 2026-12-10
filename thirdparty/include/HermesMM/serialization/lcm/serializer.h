#pragma once

#include <cstddef>
#include "HermesMM/serialization/common/exception.h"

namespace hermesmm
{
    namespace lcm
    {
        namespace internal
        {
            template <typename T, typename DatatypeInformation>
            class Serializer
            {
                public:
                    static DatatypeInformation GetDataTypeInformation()
                    {
                        static const DatatypeInformation datatype_info = []() {
                            DatatypeInformation info{};
                            T msg{};
                            info.encoding = "lcm";
                            info.name = msg.getTypeName();
                            info.descriptor = "";
                            return info;
                        }();
                        return datatype_info;
                    }
                    
                    static bool AcceptsDataWithType(const DatatypeInformation& datatype_info_)
                    {
                        const auto& own_datatype_information = GetDataTypeInformation();

                        return
                            datatype_info_.encoding == own_datatype_information.encoding
                        && datatype_info_.name == own_datatype_information.name;
                    }

                    static size_t MessageSize(const T& msg_)
                    {
                        return msg_.getEncodedSize();
                    }

                    static bool Serialize(const T& msg_, void* buffer_, size_t size_)
                    {
                        if (msg_.encode(buffer_, 0, static_cast<int>(size_)) < 0) {
                            return false;
                        }
                        return true;
                    }

                    static T Deserialize(const void* buffer_, size_t size_, const DatatypeInformation& /*data_type_info_*/)
                    {
                        T msg;
                        // we try to parse the message from the received buffer
                        if (msg.decode(buffer_, 0, static_cast<int>(size_)) > 0)
                        {
                            return msg;
                        } else {
                            throw DeserializationException("Could not parse protobuf message");
                        }
                    }
            };
        }
    }
}