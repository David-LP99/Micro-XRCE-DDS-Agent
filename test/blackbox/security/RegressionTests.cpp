// Copyright 2026 Proyectos y Sistemas de Mantenimiento SL (eProsima).
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <uxr/agent/Root.hpp>
#include <uxr/agent/utils/Conversion.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace eprosima {
namespace uxr {
namespace testing {

class RegressionTests : public ::testing::Test
{
protected:

    RegressionTests()
    {
        root_.load_config_file("./agent.refs");
    }

    ~RegressionTests()
    {
        root_.reset();
    }

    /*
     * Creates a client on the CED middleware with a participant and, under it,
     * a topic named 'topic_name' and a subscriber.
     */
    void create_ced_subscriber_tree(
            const std::string& topic_name,
            std::shared_ptr<ProxyClient>& client)
    {
        dds::xrce::AGENT_Representation agent_representation;
        dds::xrce::CLIENT_Representation client_representation;
        client_representation.xrce_cookie(dds::xrce::XRCE_COOKIE);
        client_representation.xrce_version(dds::xrce::XRCE_VERSION);
        client_representation.xrce_vendor_id(vendor_id_);
        client_representation.client_key(client_key_);
        client_representation.session_id(0x00);
        client_representation.mtu(512);
        dds::xrce::ResultStatus response = root_.create_client(
            client_representation,
            agent_representation,
            Middleware::Kind::CED);
        ASSERT_EQ(dds::xrce::STATUS_OK, response.status());
        client = root_.get_client(client_representation.client_key());
        ASSERT_NE(nullptr, client);

        dds::xrce::ObjectVariant object_variant;

        dds::xrce::OBJK_PARTICIPANT_Representation participant_representation;
        participant_representation.domain_id(0);
        participant_representation.representation().object_reference("participant");
        object_variant.participant(participant_representation);
        response = client->create_object(ced_creation_mode_, ced_participant_id_, object_variant);
        ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

        dds::xrce::OBJK_TOPIC_Representation topic_representation;
        topic_representation.participant_id(ced_participant_id_);
        topic_representation.representation().object_reference(topic_name);
        object_variant.topic(topic_representation);
        response = client->create_object(ced_creation_mode_, ced_topic_id_, object_variant);
        ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

        dds::xrce::OBJK_SUBSCRIBER_Representation subscriber_representation;
        subscriber_representation.participant_id(ced_participant_id_);
        subscriber_representation.representation().string_representation("");
        object_variant.subscriber(subscriber_representation);
        response = client->create_object(ced_creation_mode_, ced_subscriber_id_, object_variant);
        ASSERT_EQ(dds::xrce::STATUS_OK, response.status());
    }

    /*
     * Creates a datareader for 'topic_name' under the subscriber of create_ced_subscriber_tree().
     */
    dds::xrce::ResultStatus create_ced_datareader(
            const std::shared_ptr<ProxyClient>& client,
            const std::string& topic_name)
    {
        dds::xrce::ObjectVariant object_variant;
        dds::xrce::DATAREADER_Representation datareader_representation;
        datareader_representation.subscriber_id(ced_subscriber_id_);
        datareader_representation.representation().object_reference(topic_name + "__dr");
        object_variant.data_reader(datareader_representation);
        return client->create_object(ced_creation_mode_, ced_datareader_id_, object_variant);
    }

    dds::xrce::CLIENT_Representation generate_client_representation() const
    {
        dds::xrce::CLIENT_Representation client_representation;
        client_representation.xrce_cookie(dds::xrce::XRCE_COOKIE);
        client_representation.xrce_version(dds::xrce::XRCE_VERSION);
        client_representation.xrce_vendor_id(vendor_id_);
        client_representation.client_key(client_key_);
        client_representation.session_id(0x00);
        client_representation.mtu(512);
        return client_representation;
    }

    eprosima::uxr::Root root_;
    const dds::xrce::ClientKey client_key_      = {{0xF1, 0xF2, 0xF3, 0xF4}};
    const dds::xrce::XrceVendorId vendor_id_    = {{0x00, 0x01}};

    const dds::xrce::CreationMode ced_creation_mode_ = []()
            {
                dds::xrce::CreationMode creation_mode;
                creation_mode.reuse(false);
                creation_mode.replace(true);
                return creation_mode;
            }();
    const dds::xrce::ObjectPrefix ced_participant_id_  = {{0x00, 0x11}};
    const dds::xrce::ObjectPrefix ced_topic_id_        = {{0x00, 0x12}};
    const dds::xrce::ObjectPrefix ced_subscriber_id_   = {{0x00, 0x14}};
    const dds::xrce::ObjectPrefix ced_datareader_id_   = {{0x00, 0x16}};
};

TEST_F(RegressionTests, CreateClientRejectsInvalidHardLivelinessProperty)
{
    dds::xrce::ResultStatus response;
    dds::xrce::AGENT_Representation agent_representation;
    dds::xrce::CLIENT_Representation client_representation = generate_client_representation();

    // A 'uxr_hl' property is not a number must be rejected.
    dds::xrce::Property hl_property;
    hl_property.name("uxr_hl");
    hl_property.value("x");
    client_representation.properties(dds::xrce::PropertySeq{hl_property});

    ASSERT_NO_THROW(response = root_.create_client(
                client_representation,
                agent_representation,
                Middleware::Kind::FASTDDS));
    EXPECT_EQ(dds::xrce::STATUS_ERR_INVALID_DATA, response.status());
    EXPECT_EQ(nullptr, root_.get_client(client_key_));

    // A 'uxr_hl' property is negative must be rejected.
    hl_property.name("uxr_hl");
    hl_property.value("-1");
    client_representation.properties(dds::xrce::PropertySeq{hl_property});

    ASSERT_NO_THROW(response = root_.create_client(
                client_representation,
                agent_representation,
                Middleware::Kind::FASTDDS));
    EXPECT_EQ(dds::xrce::STATUS_ERR_INVALID_DATA, response.status());
    EXPECT_EQ(nullptr, root_.get_client(client_key_));

    // A valid 'uxr_hl' property is not rejected.
    hl_property.name("uxr_hl");
    hl_property.value("27");
    client_representation.properties(dds::xrce::PropertySeq{hl_property});

    ASSERT_NO_THROW(response = root_.create_client(
                client_representation,
                agent_representation,
                Middleware::Kind::FASTDDS));
    EXPECT_EQ(dds::xrce::STATUS_OK, response.status());
    EXPECT_NE(nullptr, root_.get_client(client_key_));
}

TEST_F(RegressionTests, DeleteClientReleasesProxyAndParticipant)
{
    dds::xrce::CLIENT_Representation client_representation;
    client_representation.xrce_cookie(dds::xrce::XRCE_COOKIE);
    client_representation.xrce_version(dds::xrce::XRCE_VERSION);
    client_representation.xrce_vendor_id(vendor_id_);
    client_representation.client_key(client_key_);
    client_representation.session_id(0x01);
    client_representation.mtu(512);

    dds::xrce::AGENT_Representation agent_representation;

    // Create client.
    auto response = root_.create_client(
        client_representation, agent_representation, Middleware::Kind::FASTDDS);
    ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

    // Ensure that the ProxyClient is still alive.
    const std::weak_ptr<ProxyClient> proxy = root_.get_client(client_key_);
    ASSERT_FALSE(proxy.expired());

    // Prepare a weak pointer to observe the participant and ensure that it is still alive.
    std::weak_ptr<XRCEObject> participant;
    {
        auto client = proxy.lock();
        ASSERT_NE(client, nullptr);

        // Create participant.
        dds::xrce::OBJK_PARTICIPANT_Representation representation;
        representation.domain_id(0);
        representation.representation().object_reference("default_xrce_participant");

        dds::xrce::ObjectVariant object;
        object.participant(representation);

        dds::xrce::CreationMode creation_mode{};
        response = client->create_object(
            creation_mode, conversion::raw_to_objectprefix(0), object);
        ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

        participant = client->get_object(
            conversion::raw_to_objectid(0, dds::xrce::OBJK_PARTICIPANT));
    }
    ASSERT_FALSE(participant.expired());

    // Delete the client.
    ASSERT_EQ(dds::xrce::STATUS_OK, root_.delete_client(client_key_).status());

    // Ensure that the ProxyClient is released when the client is deleted,
    // even if it has a live participant, this prevents the participant from keeping
    // the ProxyClient alive and causing a memory leak.
    EXPECT_TRUE(proxy.expired());

    // Ensure that the participant is released when the client is deleted.
    EXPECT_TRUE(participant.expired());
}

/*
 * Replacing a participant (CREATE with REPLACE) removes only the participant object, its
 * subscriber remains. Creating a datareader under that subscriber must not access the
 * participant that was replaced.
 */
TEST_F(RegressionTests, CedSubscriberOutlivesReplacedParticipant)
{
    const std::string topic_name = "ced_replaced_participant_topic";
    std::shared_ptr<ProxyClient> client;
    ASSERT_NO_FATAL_FAILURE(create_ced_subscriber_tree(topic_name, client));

    /* Replace the participant. */
    dds::xrce::ObjectVariant object_variant;
    dds::xrce::OBJK_PARTICIPANT_Representation participant_representation;
    participant_representation.domain_id(0);
    participant_representation.representation().object_reference("participant");
    object_variant.participant(participant_representation);
    dds::xrce::ResultStatus response = client->create_object(ced_creation_mode_, ced_participant_id_, object_variant);
    ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

    /* Create a datareader under the remaining subscriber. */
    response = create_ced_datareader(client, topic_name);
    EXPECT_EQ(dds::xrce::STATUS_OK, response.status());
}

/*
 * Deleting a participant removes only the participant object, its subscriber remains.
 * Creating a datareader under that subscriber must not access the deleted participant.
 */
TEST_F(RegressionTests, CedSubscriberOutlivesDeletedParticipant)
{
    const std::string topic_name = "ced_deleted_participant_topic";
    std::shared_ptr<ProxyClient> client;
    ASSERT_NO_FATAL_FAILURE(create_ced_subscriber_tree(topic_name, client));

    /* Delete the participant. */
    dds::xrce::ResultStatus response = client->delete_object(ced_participant_id_);
    ASSERT_EQ(dds::xrce::STATUS_OK, response.status());

    /* Create a datareader under the remaining subscriber. */
    response = create_ced_datareader(client, topic_name);
    EXPECT_EQ(dds::xrce::STATUS_OK, response.status());
}

} // namespace testing
} // namespace uxr
} // namespace eprosima

int main(
        int args,
        char** argv)
{
    ::testing::InitGoogleTest(&args, argv);
    return RUN_ALL_TESTS();
}
