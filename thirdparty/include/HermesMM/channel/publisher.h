#pragma once

#include "HermesMM/hermesmm_sdk_export.h"
#include "HermesMM/hermesmm_core.h"

#include "HermesMM/channel/types.h"
#include "HermesMM/channel/payload_writer.h"

#include <memory>
#include <string>

namespace hermesmm
{
    class CPublisherImpl;

    /**
     * @brief hermesmm CPublisher class.
     **/
    class HERMESMM_API CPublisher
    {
        public:
            static constexpr long long DEFAULT_TIME_ARGUMENT = -1;  /*!< Use DEFAULT_TIME_ARGUMENT in the `Send()` function to let hermesmm determine the send timestamp */

            /**
             * @brief Constructor.
             *
             * @param topic_name_      Unique topic name.
             * @param data_type_info_  Topic data type information (encoding, type, descriptor).
             * @param config_          Optional configuration parameters.
            **/
            CPublisher(const std::string& topic_name_, const SDataTypeInformation& data_type_info_, const core::HermesMMCore& config_);

            /**
             * @brief Constructor.
             *
             * @param topic_name_      Unique topic name.
             * @param data_type_info_  Topic data type information (encoding, type, descriptor).
             * @param event_callback_  The publisher event callback funtion.
             * @param config_          Optional configuration parameters.
            **/
            CPublisher(const std::string& topic_name_, const SDataTypeInformation& data_type_info_, const PubEventCallbackT& event_callback_, const core::HermesMMCore& config_);

            /**
             * @brief Destructor.
            **/
            virtual ~CPublisher();

            /**
             * @brief CPublisher are non-copyable
            **/
            CPublisher(const CPublisher&) = delete;

            /**
             * @brief CPublisher are non-copyable
            **/
            CPublisher& operator=(const CPublisher&) = delete;

            /**
             * @brief CPublisher are move-enabled
            **/
            CPublisher(CPublisher&& rhs) noexcept;

            /**
             * @brief CPublisher are move-enabled
            **/
            CPublisher& operator=(CPublisher&& rhs) noexcept;

            /**
             * @brief Send a message to all subscribers.
             *
             * @param buf_    Pointer to content buffer.
             * @param len_    Length of buffer.
             * @param time_   Send time (-1 = use hermesmm system time in us, default = -1).
             *
             * @return  True if succeeded, false if not.
            **/
            bool Send(const void* buf_, size_t len_, long long time_ = DEFAULT_TIME_ARGUMENT);

            /**
             * @brief Send a message to all subscribers.
             *
             * @param payload_  Payload writer.
             * @param time_     Send time (-1 = use hermesmm system time in us, default = -1).
             *
             * @return  True if succeeded, false if not.
            **/
            bool Send(CPayloadWriter& payload_, long long time_ = DEFAULT_TIME_ARGUMENT);

            /**
             * @brief Send a message to all subscribers.
             *
             * @param payload_  Payload string.
             * @param time_     Send time (-1 = use hermesmm system time in us, default = -1).
             *
             * @return  True if succeeded, false if not.
            **/
            bool Send(const std::string& payload_, long long time_ = DEFAULT_TIME_ARGUMENT);

            /**
             * @brief Query the number of subscribers.
             *
             * @return  Number of subscribers.
            **/
            size_t GetSubscriberCount() const;

            /**
             * @brief Retrieve the topic name.
             *
             * @return  The topic name.
            **/
            const std::string& GetTopicName() const;

            /**
             * @brief Retrieve the topic id.
             *
             * @return  The topic id.
            **/
            const STopicId& GetTopicId() const;

            /**
             * @brief Gets description of the connected topic.
             *
             * @return  The topic information.
            **/
            const SDataTypeInformation& GetDataTypeInformation() const;

        private:
            std::unique_ptr<CPublisherImpl> m_publisher_impl;
    };

}
