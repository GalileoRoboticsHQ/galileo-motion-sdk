#pragma once

#include "HermesMM/serialization/common/publisher.h"
#include "HermesMM/serialization/lcm/serializer.h"

namespace hermesmm
{
    namespace lcm
    {
        /**
         * @brief hermesmm lcm publisher class.
         *
         * Publisher template class for lcm messages. For details see documentation of CPublisher class.
         *
        **/
        template <typename T>
            using CPublisher = CMessagePublisher<T, internal::Serializer<T, ::hermesmm::SDataTypeInformation>>;
    }
}
