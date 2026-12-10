#pragma once


#include "HermesMM/hermesmm_sdk_export.h"
#include "HermesMM/hermesmm_core.h"

#include "HermesMM/channel/types.h"
#include "HermesMM/channel/payload_writer.h"

#include <memory>
#include <string>

namespace hermesmm
{
    class CSubscriberImpl;

    /**
     * @brief hermesmm CSubscriber class.
     **/
    class HERMESMM_API CSubscriber
    {
        public:
            /**
             * @brief Constructor.
             *
             * @param topic_name_      Unique topic name.
             * @param data_type_info_  Topic data type information (encoding, type, descriptor).
             * @param config_          Optional configuration parameters.
            **/
            CSubscriber(const std::string& topic_name_, const SDataTypeInformation& data_type_info_, const core::HermesMMCore& config_);

            /**
             * @brief Constructor with event callback registration.
             *
             * @param topic_name_      Unique topic name.
             * @param data_type_info_  Topic data type information (encoding, type, descriptor).
             * @param event_callback_  Callback for subscriber events.
             * @param config_          Configuration parameters.
            **/
            CSubscriber(const std::string& topic_name_, const SDataTypeInformation& data_type_info_, const SubEventCallbackT& event_callback_, const core::HermesMMCore& config_);

            /**
             * @brief Destructor.
            **/
            virtual ~CSubscriber();

            /**
             * @brief CSubscriber are non-copyable.
            **/
            CSubscriber(const CSubscriber&) = delete;

            /**
             * @brief CSubscriber are non-copyable.
            **/
            CSubscriber& operator=(const CSubscriber&) = delete;

            /**
             * @brief CSubscriber are move-enabled.
            **/
            CSubscriber(CSubscriber&& rhs) noexcept;

            /**
             * @brief CSubscriber are move-enabled.
            **/
            CSubscriber& operator=(CSubscriber&& rhs) noexcept;

            /**
             * @brief Set/overwrite callback function for incoming receives.
             *
             * @param callback_  The callback function to set.
            **/
            void SetReceiveCallback(ReceiveCallbackT callback_);

            /**
             * @brief Remove callback function for incoming receives.
            **/
            void RemoveReceiveCallback();

            /**
             * @brief Query the number of connected publishers.
             *
             * @return  Number of publishers.
            **/
            size_t GetPublisherCount() const;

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
             * @brief Retrieve the topic information.
             *
             * @return  The topic information.
            **/
            const SDataTypeInformation& GetDataTypeInformation() const;

    private:
        std::unique_ptr<CSubscriberImpl> m_subscriber_impl;
    };
}
