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
