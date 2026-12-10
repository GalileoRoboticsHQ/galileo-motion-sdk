#pragma once

#include "HermesMM/serialization/common/subscriber.h"
#include "HermesMM/serialization/lcm/serializer.h"

namespace hermesmm
{
    namespace lcm
    {
        /**
         * @brief  hermesmm lcm subscriber class.
         *
         * Subscriber template  class for lcm messages. For details see documentation of CSubscriber class.
         *
        **/
        template <typename T>
        using CSubscriber = CMessageSubscriber<T, internal::Serializer<T, ::hermesmm::SDataTypeInformation>>;
    }
}

