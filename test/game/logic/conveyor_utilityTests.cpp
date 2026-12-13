// This file is subject to the terms and conditions defined in 'LICENSE' in the source code package

#include <gtest/gtest.h>

#include "game/logic/conveyor_utility.h"

#include <functional>
#include <utility>

#include "jactorioTests.h"

#include "game/world/world.h"
#include "proto/container_entity.h"
#include "proto/tile.h"
#include "proto/transport_belt.h"

namespace jactorio::game
{
    class ConveyorUtilityTest : public testing::Test
    {
    protected:
        /// Logic group chosen for the tests
        static constexpr LogicGroup kLogicGroup_ = LogicGroup::splitter;

        World world_;
        proto::TransportBelt transBelt_;
        proto::Sprite sprite_;

        proto::Splitter splitter_;

        void SetUp() override {
            world_.EmplaceChunk({0, 0});

            // Conveyor utility requires tex coord id when setting up conveyor
            transBelt_.sprite  = &sprite_;
            sprite_.texCoordId = 1234;

            splitter_.SetWidth(2);
        }
    };

    TEST_F(ConveyorUtilityTest, GetConveyorDataConveyor) {
        auto& con_data = TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_);

        EXPECT_EQ(GetConveyorInfo(world_, {0, 0}).second, &con_data);
    }

    TEST_F(ConveyorUtilityTest, GetConveyorDataSplitter) {
        proto::Splitter splitter;
        splitter.SetWidth(2);

        auto& splitter_data = TestSetupBlankSplitter(world_, {0, 0}, Orientation::up, splitter);

        EXPECT_EQ(GetConveyorInfo(world_, {0, 0}).second, &splitter_data);
        EXPECT_EQ(GetConveyorInfo(world_, {1, 0}).second, &splitter_data.right);
    }

    TEST_F(ConveyorUtilityTest, GetConveyorDataSplitterInverted) {
        proto::Splitter splitter;
        splitter.SetWidth(2);

        auto& splitter_data = TestSetupBlankSplitter(world_, {0, 0}, Orientation::left, splitter);

        EXPECT_EQ(GetConveyorInfo(world_, {0, 1}).second, &splitter_data);
        EXPECT_EQ(GetConveyorInfo(world_, {0, 0}).second, &splitter_data.right);
    }


    /// Should gracefully handle no tile above
    TEST_F(ConveyorUtilityTest, ConnectUpNoTileAbove) {
        TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_);

        ConveyorConnectUp(world_, {0, 0});
    }

    /// Should gracefully handle no struct above
    TEST_F(ConveyorUtilityTest, ConnectUpNoStructAbove) {
        TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_);

        ConveyorConnectUp(world_, {0, 1});
    }

    /// Should gracefully handle entity not a conveyor struct
    TEST_F(ConveyorUtilityTest, ConnectUpNonStruct) {
        const proto::ContainerEntity container_proto;

        TestSetupContainer(world_, {0, 0}, Orientation::up, container_proto);
        TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_);

        ConveyorConnectUp(world_, {0, 1});
    }

    /// Do not connect to itself if the struct spans multiple tiles
    TEST_F(ConveyorUtilityTest, ConnectUpNoConnectSelf) {
        auto& structure = TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_).structure;
        TestSetupConveyor(world_, {0, 1}, transBelt_, structure);

        ConveyorConnectUp(world_, {0, 1});

        EXPECT_EQ(structure->target, nullptr);
    }

    /// A conveyor pointing to another one will set the target of the former to the latter
    TEST_F(ConveyorUtilityTest, ConnectUpLeading) {
        // ^
        // ^

        auto& con_struct_ahead = *TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_).structure;
        auto& con_struct       = *TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_).structure;

        ConveyorConnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct.target, &con_struct_ahead);
    }

    /// A conveyor placed in front of another one will set the target of the neighbor
    TEST_F(ConveyorUtilityTest, ConnectUpTrailing) {
        //  v
        //  >

        auto& con_struct_d = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        auto& con_struct_r = *TestSetupConveyor(world_, {0, 1}, Orientation::right, transBelt_).structure;

        ConveyorConnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct_d.target, &con_struct_r);
    }

    /// Do not connect conveyors with orientations pointed at each other
    TEST_F(ConveyorUtilityTest, ConnectUpPointedTowardsEachOther) {
        // v
        // ^

        auto& con_struct_d = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        auto& con_struct_u = *TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_).structure;

        ConveyorConnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct_d.target, nullptr);
        EXPECT_EQ(con_struct_u.target, nullptr);
    }

    /// When connecting to a conveyor, it should store the target's structIndex as sideInsertIndex
    TEST_F(ConveyorUtilityTest, ConnectUpSetStructIndex) {
        // >
        // ^

        auto& con_data_r   = TestSetupConveyor(world_, {0, 0}, Orientation::right, transBelt_);
        auto& con_struct_u = *TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_).structure;

        con_data_r.structIndex = 10;

        ConveyorConnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct_u.sideInsertIndex, 10);
    }

    /// A conveyor pointing to another one will set the target of the former to the latter
    TEST_F(ConveyorUtilityTest, ConnectRightLeading) {
        // > >

        auto& con_struct       = *TestSetupConveyor(world_, {0, 0}, Orientation::right, transBelt_).structure;
        auto& con_struct_ahead = *TestSetupConveyor(world_, {1, 0}, Orientation::right, transBelt_).structure;

        ConveyorConnectRight(world_, {0, 0});

        EXPECT_EQ(con_struct.target, &con_struct_ahead);
    }

    /// A conveyor pointing to another one will set the target of the former to the latter
    TEST_F(ConveyorUtilityTest, ConnectDownLeading) {
        // v
        // v

        auto& con_struct       = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        auto& con_struct_ahead = *TestSetupConveyor(world_, {0, 1}, Orientation::down, transBelt_).structure;

        ConveyorConnectDown(world_, {0, 0});

        EXPECT_EQ(con_struct.target, &con_struct_ahead);
    }

    /// A conveyor pointing to another one will set the target of the former to the latter
    TEST_F(ConveyorUtilityTest, ConnectLeftLeading) {
        // < <

        auto& con_struct_ahead = *TestSetupConveyor(world_, {0, 0}, Orientation::left, transBelt_).structure;
        auto& con_struct       = *TestSetupConveyor(world_, {1, 0}, Orientation::left, transBelt_).structure;

        ConveyorConnectLeft(world_, {1, 0});

        EXPECT_EQ(con_struct.target, &con_struct_ahead);
    }

    /// Splitter front/rear can be connected
    TEST_F(ConveyorUtilityTest, ConnectSplitterFront) {
        // S
        // S v

        auto& splitter   = TestSetupSplitter(world_, {0, 0}, Orientation::right, splitter_);
        auto& con_struct = *TestSetupConveyor(world_, {1, 1}, Orientation::down, transBelt_).structure;

        ConveyorConnectLeft(world_, {1, 1});
        EXPECT_EQ(splitter.right.structure->target, &con_struct);
    }

    /// Splitter sides cannot be connected to
    TEST_F(ConveyorUtilityTest, DoNotConnectSplitterSide) {
        // v
        // S
        // S

        auto& con_struct = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        TestSetupSplitter(world_, {0, 1}, Orientation::right, splitter_);

        ConveyorConnectDown(world_, {0, 0});
        EXPECT_EQ(con_struct.target, nullptr);
    }

    /// Splitter built last
    TEST_F(ConveyorUtilityTest, DoNotConnectSplitterSide2) {
        // v
        // S
        // S

        auto& con_struct = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        TestSetupSplitter(world_, {0, 1}, Orientation::right, splitter_);

        ConveyorConnectUp(world_, {0, 1});
        EXPECT_EQ(con_struct.target, nullptr);
    }

    TEST_F(ConveyorUtilityTest, SplitterDoNotConnectSplitterSide) {
        //
        // <S
        // <S
        //  S S
        TestSetupSplitter(world_, {0, 0}, Orientation::left, splitter_);
        auto& splitter_data = TestSetupSplitter(world_, {0, 2}, Orientation::up, splitter_);

        ConveyorConnectUp(world_, {0, 2});
        EXPECT_EQ(splitter_data.structure->target, nullptr);
        EXPECT_EQ(splitter_data.right.structure->target, nullptr);
    }

    //
    //
    //
    //
    //

    TEST_F(ConveyorUtilityTest, DisconnectUpToNeighbor) {
        auto& con_struct        = *TestSetupConveyor(world_, {0, 1}, Orientation::down, transBelt_).structure;
        auto& con_struct_behind = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;

        con_struct_behind.target = &con_struct;

        ConveyorDisconnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct_behind.target, nullptr);
    }

    /// Only disconnects the conveyor above, not itself
    TEST_F(ConveyorUtilityTest, DisconnectUpNoDisconnectSelf) {
        auto& con_struct_ahead = *TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_).structure;
        auto& con_struct       = *TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_).structure;

        con_struct.target = &con_struct_ahead;

        ConveyorDisconnectUp(world_, {0, 1});

        EXPECT_EQ(con_struct.target, &con_struct_ahead);
    }

    /// If neighbor segment connects to current and bends, the bend must be removed after disconnecting
    TEST_F(ConveyorUtilityTest, DisconnectUpFromNeighborBending) {
        auto& con_data_above = TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_);
        auto& con_struct     = *TestSetupConveyor(world_, {0, 1}, Orientation::right, transBelt_).structure;

        auto& con_struct_ahead = *con_data_above.structure;

        con_data_above.structIndex = 1; // Should subtract 1

        con_struct_ahead.target          = &con_struct;
        con_struct_ahead.terminationType = ConveyorStruct::TerminationType::bend_left;

        con_struct_ahead.length     = 2;
        con_struct_ahead.headOffset = 1;


        ConveyorDisconnectUp(world_, {0, 1});

        EXPECT_EQ(con_data_above.structIndex, 0);
        EXPECT_EQ(con_struct_ahead.target, nullptr);
        EXPECT_EQ(con_struct_ahead.terminationType, ConveyorStruct::TerminationType::straight);
        EXPECT_EQ(con_struct_ahead.length, 1);
        EXPECT_EQ(con_struct_ahead.headOffset, 0);
    }

    TEST_F(ConveyorUtilityTest, DisconnectRightToNeighbor) {
        auto& con_struct        = *TestSetupConveyor(world_, {0, 0}, Orientation::left, transBelt_).structure;
        auto& con_struct_behind = *TestSetupConveyor(world_, {1, 0}, Orientation::left, transBelt_).structure;

        con_struct_behind.target = &con_struct;

        ConveyorDisconnectRight(world_, {0, 0});

        EXPECT_EQ(con_struct_behind.target, nullptr);
    }

    TEST_F(ConveyorUtilityTest, DisconnectDownToNeighbor) {
        auto& con_struct        = *TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_).structure;
        auto& con_struct_behind = *TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_).structure;

        con_struct_behind.target = &con_struct;

        ConveyorDisconnectDown(world_, {0, 0});

        EXPECT_EQ(con_struct_behind.target, nullptr);
    }

    TEST_F(ConveyorUtilityTest, DisconnectLeftToNeighbor) {
        auto& con_struct        = *TestSetupConveyor(world_, {1, 0}, Orientation::right, transBelt_).structure;
        auto& con_struct_behind = *TestSetupConveyor(world_, {0, 0}, Orientation::right, transBelt_).structure;

        con_struct_behind.target = &con_struct;

        ConveyorDisconnectLeft(world_, {1, 0});

        EXPECT_EQ(con_struct_behind.target, nullptr);
    }

    //
    //
    //
    //
    //

    class ConveyorGroupingTest : public testing::Test
    {
    protected:
        /// Logic group chosen for the tests
        static constexpr LogicGroup kLogicGroup_ = LogicGroup::splitter;

        proto::Splitter splitter_;
        proto::TransportBelt transBelt_;

        void SetUp() override {
            splitter_.SetWidth(2);
        }

        /// Checks if conveyor at current coords with current_direction
        /// grouped with other conveyor at other_coord with other_direction
        /// \param compare Function which can be used to do additional comparisons
        /// \return true if grouped
        J_NODISCARD bool TestGrouping(
            const WorldCoord other_coord,
            const Orientation other_direction,
            const WorldCoord current_coord,
            const Orientation direction,
            const std::function<
                void(const World& world, proto::ConveyorData& current, const proto::ConveyorData& other)>& compare =
                [](auto&, auto&, auto&) {}) const {

            World world; // Cannot use test's world since this is building at the same tile multiple times
            world.EmplaceChunk({0, 0});

            // For testing grouping across chunk boundaries
            world.EmplaceChunk({0, -1});
            world.EmplaceChunk({0, 1});
            world.EmplaceChunk({-1, 0});
            world.EmplaceChunk({1, 0});

            auto& other_con_data = TestSetupConveyor(world, other_coord, other_direction, transBelt_);
            ConveyorCreate(world, other_coord, other_con_data, other_direction, kLogicGroup_);

            auto& con_data = TestSetupConveyor(world, current_coord, direction, transBelt_);
            ConveyorCreate(world, current_coord, con_data, direction, kLogicGroup_);

            compare(world, con_data, other_con_data);

            return con_data.structure == other_con_data.structure;
        }
    };

    /// Using ahead conveyor structure in same direction is prioritized over creating a new conveyor structure
    TEST_F(ConveyorGroupingTest, ConveyorCreateGroupAhead) {
        auto compare_func =
            [](const World& /*world*/, const proto::ConveyorData& current, const proto::ConveyorData& other) {
                EXPECT_EQ(current.structure->length, 2);

                EXPECT_EQ(other.structIndex, 0);
                EXPECT_EQ(current.structIndex, 1);
            };

        EXPECT_TRUE(TestGrouping({0, 0}, Orientation::up, {0, 1}, Orientation::up, compare_func));
        EXPECT_TRUE(TestGrouping({1, 0}, Orientation::right, {0, 0}, Orientation::right, compare_func));
        EXPECT_TRUE(TestGrouping({0, 1}, Orientation::down, {0, 0}, Orientation::down, compare_func));
        EXPECT_TRUE(TestGrouping({0, 0}, Orientation::left, {1, 0}, Orientation::left, compare_func));
    }

    /// Cannot use ahead conveyor if it is in different direction
    TEST_F(ConveyorGroupingTest, ConveyorCreateGroupAheadDifferentDirection) {
        EXPECT_FALSE(TestGrouping({0, 0}, Orientation::right, {0, 1}, Orientation::up));
        EXPECT_FALSE(TestGrouping({0, 0}, Orientation::up, {0, 1}, Orientation::down));
    }

    /// Grouping with behind conveyor prioritized over creating a new conveyor structure
    TEST_F(ConveyorGroupingTest, ConveyorCreateGroupBehind) {
        auto compare_func =
            [](const World& world, const proto::ConveyorData& current, const proto::ConveyorData& other) {
                EXPECT_EQ(world.LogicGet(kLogicGroup_).size(), 1);

                EXPECT_EQ(current.structure->length, 2);

                EXPECT_EQ(current.structIndex, 0);
                EXPECT_EQ(other.structIndex, 1);
            };

        EXPECT_TRUE(TestGrouping({0, 1}, Orientation::up, {0, 0}, Orientation::up, compare_func));
        EXPECT_TRUE(TestGrouping({0, 0}, Orientation::right, {1, 0}, Orientation::right, compare_func));
        EXPECT_TRUE(TestGrouping({0, 0}, Orientation::down, {0, 1}, Orientation::down, compare_func));
        EXPECT_TRUE(TestGrouping({1, 0}, Orientation::left, {0, 0}, Orientation::left, compare_func));
    }

    /// Conveyors will not group across chunk boundaries
    TEST_F(ConveyorGroupingTest, ConveyorCreateNoGroupCrossChunk) {
        EXPECT_FALSE(TestGrouping({0, -1}, Orientation::up, {0, 0}, Orientation::up));
        EXPECT_FALSE(TestGrouping({31, 0}, Orientation::right, {32, 0}, Orientation::right));
        EXPECT_FALSE(TestGrouping({0, 31}, Orientation::down, {0, 32}, Orientation::down));
        EXPECT_FALSE(TestGrouping({-1, 0}, Orientation::left, {0, 0}, Orientation::left));
    }

    /// Conveyors will not group with splitters (they use a different logic group)
    TEST_F(ConveyorGroupingTest, ConveyorNoGroupWithSplitter) {
        //
        // ^
        // S S
        //
        World world;
        world.EmplaceChunk({0, 0});

        TestSetupSplitter(world, {0, 1}, Orientation::up, splitter_);

        auto conveyor = TestSetupConveyor(world, {0, 0}, Orientation::up, transBelt_);
        ConveyorCreate(world, {0, 0}, conveyor, Orientation::up, LogicGroup::conveyor);

        EXPECT_EQ(conveyor.structure->length, 1);
    }

    /// The splitter will not group with conveyors
    TEST_F(ConveyorGroupingTest, ConveyorSplitterNoGroupWithConveyor) {
        //
        // ^
        // S S
        //
        World world;
        world.EmplaceChunk({0, 0});

        auto conveyor = TestSetupConveyor(world, {0, 0}, Orientation::up, transBelt_);
        ConveyorCreate(world, {0, 0}, conveyor, Orientation::up, LogicGroup::conveyor);

        TestSetupSplitter(world, {0, 1}, Orientation::up, splitter_);
        ConveyorCreate(world, {0, 1}, conveyor, Orientation::up, LogicGroup::conveyor);

        EXPECT_EQ(conveyor.structure->length, 1);
    }

    //
    //
    //
    //
    //

    /// Destroy head should unregister the head from logic updates
    TEST_F(ConveyorUtilityTest, DestroyHeadUnregisterLogic) {
        //
        // >
        //

        {
            TestSetupConveyor(world_, {0, 0}, Orientation::right, transBelt_);

            world_.LogicRegister(kLogicGroup_, {0, 0}, TileLayer::entity);
        }

        ConveyorDestroy(world_, {0, 0}, kLogicGroup_);

        auto* con_data = world_.GetTile({0, 0}, TileLayer::entity)->GetUniqueData<proto::ConveyorData>();
        ASSERT_NE(con_data, nullptr);
        EXPECT_EQ(con_data->structure, nullptr);

        EXPECT_TRUE(world_.LogicGet(kLogicGroup_).empty());
    }

    /// Removing beginning of grouped conveyor segment with bending termination
    /// Creates new segment with what was the second tile now the head
    TEST_F(ConveyorUtilityTest, DestroyHeadBendingTermination) {
        //
        // > > v
        //

        {
            auto& head_con_data       = TestSetupConveyor(world_, {1, 0}, Orientation::right, transBelt_);
            head_con_data.structIndex = 1;
            head_con_data.structure->terminationType = ConveyorStruct::TerminationType::bend_right;
            head_con_data.structure->length          = 3;

            TestSetupConveyor(world_, {0, 0}, transBelt_, head_con_data.structure);

            TestSetupConveyor(world_, {2, 0}, Orientation::down, transBelt_);


            world_.LogicRegister(kLogicGroup_, {1, 0}, TileLayer::entity);
            world_.LogicRegister(kLogicGroup_, {2, 0}, TileLayer::entity);
        }

        ConveyorDestroy(world_, {1, 0}, kLogicGroup_);


        auto [behind_proto, behind_con_data] = GetConveyorInfo(world_, {0, 0});
        ASSERT_NE(behind_con_data, nullptr);

        EXPECT_EQ(behind_con_data->structure->length, 1);
        EXPECT_EQ(behind_con_data->structure->terminationType, ConveyorStruct::TerminationType::straight);

        EXPECT_EQ(world_.LogicGet(kLogicGroup_).size(), 2);
        // Ensure not unregister the wrong one
        EXPECT_EQ(world_.LogicGet(kLogicGroup_)[0].coord, WorldCoord(2, 0)); // Oldest
        EXPECT_EQ(world_.LogicGet(kLogicGroup_)[1].coord, WorldCoord(0, 0));
    }

    /// Removing middle of grouped conveyor segment
    /// Create new segment behind, shorten segment ahead
    TEST_F(ConveyorUtilityTest, DestroyMiddle) {
        //
        // > > /> > >
        //

        {
            auto& head_con_data                 = TestSetupConveyor(world_, {4, 0}, Orientation::right, transBelt_);
            head_con_data.structure->headOffset = 30;
            head_con_data.structure->length     = 5;

            auto& con_data_2       = TestSetupConveyor(world_, {3, 0}, transBelt_, head_con_data.structure);
            con_data_2.structIndex = 1;

            auto& con_data_3       = TestSetupConveyor(world_, {2, 0}, transBelt_, head_con_data.structure);
            con_data_3.structIndex = 2;

            auto& con_data_4       = TestSetupConveyor(world_, {1, 0}, transBelt_, head_con_data.structure);
            con_data_4.structIndex = 3;

            auto& con_data_5       = TestSetupConveyor(world_, {0, 0}, transBelt_, head_con_data.structure);
            con_data_5.structIndex = 4;
        }

        ConveyorDestroy(world_, {2, 0}, kLogicGroup_);

        auto [ahead_proto, ahead_con_data] = GetConveyorInfo(world_, {4, 0});
        ASSERT_NE(ahead_con_data, nullptr);

        EXPECT_EQ(ahead_con_data->structure->length, 2);


        auto [behind_proto, behind_con_data] = GetConveyorInfo(world_, {0, 0});
        ASSERT_NE(behind_con_data, nullptr);

        EXPECT_EQ(behind_con_data->structIndex, 1);

        EXPECT_EQ(behind_con_data->structure->length, 2);
        EXPECT_EQ(behind_con_data->structure->headOffset, 27);

        // The newly created segment was registered for logic updates
        EXPECT_EQ(world_.LogicGet(kLogicGroup_).size(), 1);
    }

    //
    //
    //
    //
    //

    TEST_F(ConveyorUtilityTest, ConveyorRenumber) {
        auto& con_data_1             = TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_);
        con_data_1.structure->length = 3;
        con_data_1.structIndex       = 5;

        auto& con_data_2       = TestSetupConveyor(world_, {0, 1}, Orientation::up, transBelt_);
        con_data_2.structIndex = 6;

        auto& con_data_3       = TestSetupConveyor(world_, {0, 2}, Orientation::up, transBelt_);
        con_data_3.structIndex = 7;

        ConveyorRenumber(world_, {0, 0}, 1);
        EXPECT_EQ(con_data_1.structIndex, 1);
        EXPECT_EQ(con_data_2.structIndex, 2);
        EXPECT_EQ(con_data_3.structIndex, 7);
    }

    TEST_F(ConveyorUtilityTest, ChangeStructure) {
        auto& new_con_struct   = TestSetupConveyor(world_, {5, 5}, Orientation::up, transBelt_).structure;
        new_con_struct->length = 3;


        auto& con_data_h             = TestSetupConveyor(world_, {0, 0}, Orientation::up, transBelt_);
        con_data_h.structure->length = 3;

        auto& con_data_2 = TestSetupConveyor(world_, {0, 1}, transBelt_, con_data_h.structure);
        auto& con_data_3 = TestSetupConveyor(world_, {0, 2}, transBelt_, con_data_h.structure);

        ConveyorChangeStructure(world_, {0, 0}, new_con_struct);
        EXPECT_EQ(con_data_h.structure, new_con_struct);
        EXPECT_EQ(con_data_2.structure, new_con_struct);
        EXPECT_EQ(con_data_3.structure, new_con_struct);
    }

    /// When changing structure, other structures which has the old structure as a target must be updated
    /// to use the new structure
    TEST_F(ConveyorUtilityTest, ChangeStructureUpdateTargets) {
        world_.EmplaceChunk({0, -1});

        auto& new_con_struct   = TestSetupConveyor(world_, {5, 5}, Orientation::left, transBelt_).structure;
        new_con_struct->length = 3;


        auto& con_data_h             = TestSetupConveyor(world_, {0, 0}, Orientation::left, transBelt_);
        con_data_h.structure->length = 200; // Should use length of new con struct, not old

        TestSetupConveyor(world_, {1, 0}, transBelt_, con_data_h.structure);
        TestSetupConveyor(world_, {2, 0}, transBelt_, con_data_h.structure);


        auto create_dependee_conveyor = [&](const WorldCoord& coord) -> proto::ConveyorData& {
            auto& dependee =
                TestSetupConveyor(world_,
                                  coord,
                                  // Orientation does not matter, it determines if is dependee based on target
                                  Orientation::up,
                                  transBelt_,
                                  ConveyorStruct::TerminationType::straight);

            dependee.structure->target = con_data_h.structure.get();

            return dependee;
        };

        // Dependee conveyors
        auto& d_con_data_1 = create_dependee_conveyor({0, -1});
        auto& d_con_data_2 = create_dependee_conveyor({1, 1});
        auto& d_con_data_3 = create_dependee_conveyor({2, -1});
        auto& d_con_data_4 = create_dependee_conveyor({3, 0});


        ConveyorChangeStructure(world_, {0, 0}, new_con_struct);

        EXPECT_EQ(d_con_data_1.structure->target, new_con_struct.get());
        EXPECT_EQ(d_con_data_2.structure->target, new_con_struct.get());
        EXPECT_EQ(d_con_data_3.structure->target, new_con_struct.get());
        EXPECT_EQ(d_con_data_4.structure->target, new_con_struct.get());
    }

    //
    //
    //
    //

    class ConveyorCalcLineOrienTest : public testing::Test
    {
    protected:
        World world_;

        void SetUp() override {
            world_.EmplaceChunk({0, 0});
        }

        /// Creates a conveyor with the provided orientation above/right/below/left of 1, 1
        auto& BuildTopConveyor(const Orientation orientation) {
            return BuildConveyor({1, 0}, orientation);
        }

        auto& BuildRightConveyor(const Orientation orientation) {
            return BuildConveyor({2, 1}, orientation);
        }

        auto& BuildBottomConveyor(const Orientation orientation) {
            return BuildConveyor({1, 2}, orientation);
        }

        auto& BuildLeftConveyor(const Orientation orientation) {
            return BuildConveyor({0, 1}, orientation);
        }

        /// Validates that a tile at coords 1,1 with the placement orientation produces the expected line
        /// orientation
        void ValidateResultOrientation(const Orientation place_orien,
                                       const proto::LineOrientation expected_l_orien) const {
            EXPECT_EQ(ConveyorCalcLineOrien(world_, {1, 1}, place_orien), expected_l_orien);
        }

    private:
        proto::TransportBelt lineProto_;

        proto::ConveyorData& BuildConveyor(const WorldCoord coord, const Orientation direction) {
            auto* tile = world_.GetTile(coord, TileLayer::entity);

            tile->SetPrototype(direction, &lineProto_);

            auto& con_data = tile->MakeUniqueData<proto::ConveyorData>();
            ConveyorCreate(world_, coord, con_data, direction, LogicGroup::conveyor);

            return con_data;
        }
    };

    /// A tile with no conveyor structure is treated as no conveyor at tile
    TEST_F(ConveyorCalcLineOrienTest, IgnoreNullptrStruct) {
        auto& l_con     = BuildLeftConveyor(Orientation::right);
        l_con.structure = nullptr;

        ValidateResultOrientation(Orientation::up, proto::LineOrientation::up);
    }

    TEST_F(ConveyorCalcLineOrienTest, RightBendUp) {
        //
        // > ^
        //
        BuildLeftConveyor(Orientation::right);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::right_up);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftBendUp) {
        //
        //  ^ <
        //
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::left_up);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftRightStraightUp) {
        //
        // > ^ <
        //
        // Top and bottom points to one line, line should be straight

        BuildLeftConveyor(Orientation::right);
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::up);
    }

    TEST_F(ConveyorCalcLineOrienTest, RightBendUpHasRightBehind) {
        //
        // > ^
        //   v
        //
        BuildLeftConveyor(Orientation::right);
        BuildBottomConveyor(Orientation::down);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::right_up);
    }

    TEST_F(ConveyorCalcLineOrienTest, RightStraightUpHasUpBehind) {
        //
        // > ^
        //   ^
        //
        BuildLeftConveyor(Orientation::right);
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::up);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftBendUpHasLeftAtLeftSide) {
        //
        // < ^ <
        //

        BuildLeftConveyor(Orientation::left);
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::up, proto::LineOrientation::left_up);
    }

    // ======================================================================

    TEST_F(ConveyorCalcLineOrienTest, DownBendRight) {
        //
        //  v
        //  >
        //
        BuildTopConveyor(Orientation::down);
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::down_right);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpBendRight) {
        //
        // >
        // ^
        //
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::up_right);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpDownStraightRight) {
        //
        // v
        // >
        // ^
        //

        BuildTopConveyor(Orientation::down);
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::right);
    }

    TEST_F(ConveyorCalcLineOrienTest, DownBendRightHasUpAtLeftSide) {
        //
        //   v
        // ^ >
        //
        BuildTopConveyor(Orientation::down);
        BuildLeftConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::down_right);
    }

    TEST_F(ConveyorCalcLineOrienTest, DownStraightRightHasRightAtLeftSide) {
        //
        //   v
        // > >
        //
        BuildTopConveyor(Orientation::down);
        BuildLeftConveyor(Orientation::right); // Points at center, center now straight
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::right);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpBendRightHasUpAbove) {
        //
        // ^
        // >
        // ^
        //
        BuildTopConveyor(Orientation::up);
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::right, proto::LineOrientation::up_right);
    }

    // ======================================================================

    TEST_F(ConveyorCalcLineOrienTest, RightBendDown) {
        //
        // > v
        //
        BuildLeftConveyor(Orientation::right);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::right_down);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftBendDown) {
        //
        // v <
        //
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::left_down);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftRightStraightDown) {
        //
        // > v <
        //
        BuildLeftConveyor(Orientation::right);
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::down);
    }

    TEST_F(ConveyorCalcLineOrienTest, RightBendDownHasLeftAbove) {
        //
        //   <
        // > v
        //
        BuildLeftConveyor(Orientation::right);
        BuildTopConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::right_down);
    }

    TEST_F(ConveyorCalcLineOrienTest, RightStraightDownHasDownAbove) {
        //
        //   v
        // > v
        //
        BuildLeftConveyor(Orientation::right);
        BuildTopConveyor(Orientation::down);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::down);
    }

    TEST_F(ConveyorCalcLineOrienTest, LeftBendDownHasLeftAtLeftSide) {
        //
        // < v <
        //
        BuildLeftConveyor(Orientation::left);
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::down, proto::LineOrientation::left_down);
    }

    // ======================================================================

    TEST_F(ConveyorCalcLineOrienTest, DownBendLeft) {
        //
        // v
        // <
        //
        BuildTopConveyor(Orientation::down);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::down_left);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpBendLeft) {
        //
        // <
        // ^
        //
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::up_left);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpDownStraightLeft) {
        //
        // v
        // <
        // ^
        //
        BuildTopConveyor(Orientation::down);
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::left);
    }

    TEST_F(ConveyorCalcLineOrienTest, DownBendLeftHasUpRightSide) {
        //
        // v
        // < ^
        //
        BuildTopConveyor(Orientation::down);
        BuildRightConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::down_left);
    }

    TEST_F(ConveyorCalcLineOrienTest, DownStraightLeftHasLeftRightSide) {
        //
        // v
        // < <
        //
        BuildTopConveyor(Orientation::down);
        BuildRightConveyor(Orientation::left);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::left);
    }

    TEST_F(ConveyorCalcLineOrienTest, UpBendLeftHasUpAbove) {
        //
        // ^
        // <
        // ^
        //
        BuildTopConveyor(Orientation::up);
        BuildBottomConveyor(Orientation::up);
        ValidateResultOrientation(Orientation::left, proto::LineOrientation::up_left);
    }

    TEST_F(ConveyorUtilityTest, IgnoreSplitters) {
        //
        // S>
        // S>
        //
        TestSetupSplitter(world_, {1, 1}, Orientation::right, splitter_);

        world_.SetTexCoordId({1, 1}, TileLayer::entity, 177);
        ConveyorUpdateLineOrien(world_, {1, 1}); // Does not change id since is splitter
        EXPECT_EQ(world_.GetTexCoordId({1, 1}, TileLayer::entity), 177);
        EXPECT_EQ(ConveyorCalcLineOrien(world_, {0, 0}, Orientation::down), proto::LineOrientation::down);
    }

    /// Should change line orientation of right neighbor from {0, 0} to up_right (Aesthetics only)
    TEST_F(ConveyorUtilityTest, UpdateNeighborLineOrientation) {
        //
        // x > >
        //   ^
        //

        auto& con_data_r_head = TestSetupConveyor(world_, {2, 0}, Orientation::right, transBelt_);
        auto& con_data_r_end  = TestSetupConveyor(world_, {1, 0}, transBelt_, con_data_r_head.structure);

        TestSetupConveyor(world_, {1, 1}, Orientation::up, transBelt_);

        ConveyorUpdateNeighborLineOrien(world_, {0, 0});

        // int value of line orientation is offset applied to Sprite tex coord id to get the right
        // line orientation rendered
        EXPECT_EQ(world_.GetTexCoordId({1, 0}, TileLayer::entity),
                  1234 + static_cast<int>(proto::LineOrientation::up_right));
    }

    TEST_F(ConveyorUtilityTest, DoNotLenghthenIntoSplitter) {
        // v
        // S
        // S
        //
        auto& con_struct = *TestSetupConveyor(world_, {0, 0}, Orientation::down, transBelt_).structure;
        TestSetupSplitter(world_, {0, 1}, Orientation::left, splitter_);

        ConveyorUpdateNeighborTermination(world_, {0, 1});
        EXPECT_EQ(con_struct.length, 1);
        EXPECT_EQ(con_struct.terminationType, ConveyorStruct::TerminationType::straight);
    }

    class ConveyorCapTest : public testing::Test
    {
    protected:
        World world_;
        Logic logic_;
        proto::Tile landTile_;
        proto::TransportBelt belt_;
        proto::Sprite sprite_;

        void EmplaceLandChunk(const ChunkCoord& c_coord) {
            auto& chunk = world_.EmplaceChunk(c_coord);
            for (auto& tile : chunk.Tiles(TileLayer::base)) {
                tile.SetPrototype(Orientation::up, &landTile_);
            }
        }

        void SetUp() override {
            landTile_.isWater = false;
            EmplaceLandChunk({0, 0});
            belt_.sprite       = &sprite_;
            sprite_.texCoordId = 1000;
        }

        void BuildBelt(const WorldCoord& coord, const Orientation dir) {
            ASSERT_TRUE(world_.Place(coord, dir, belt_));
            belt_.OnBuild(world_, logic_, coord, dir);
        }

        void RemoveBelt(const WorldCoord& coord) {
            auto* tile = world_.GetTile(coord, TileLayer::entity);
            ASSERT_NE(tile, nullptr);
            const auto dir = tile->GetOrientation();
            belt_.OnRemove(world_, logic_, coord);
            ASSERT_TRUE(world_.Remove(coord, dir));
        }

        SpriteTexCoordIndexT CapId(const proto::LineCapOrientation cap_orien) const {
            return sprite_.texCoordId + static_cast<SpriteTexCoordIndexT>(cap_orien);
        }
    };

    TEST_F(ConveyorCapTest, SingleBeltAllDirections) {
        // Up belt at {2, 2}
        BuildBelt({2, 2}, Orientation::up);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), CapId(proto::LineCapOrientation::up_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 1}, Orientation::down), CapId(proto::LineCapOrientation::up_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::up), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({1, 2}, Orientation::right), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({3, 2}, Orientation::left), 0);
        RemoveBelt({2, 2});
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 1}, Orientation::down), 0);

        // Right belt at {2, 2}
        BuildBelt({2, 2}, Orientation::right);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({1, 2}, Orientation::right),
                  CapId(proto::LineCapOrientation::right_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({3, 2}, Orientation::left), CapId(proto::LineCapOrientation::right_end));
        RemoveBelt({2, 2});

        // Down belt at {2, 2}
        BuildBelt({2, 2}, Orientation::down);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 1}, Orientation::down), CapId(proto::LineCapOrientation::down_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), CapId(proto::LineCapOrientation::down_end));
        RemoveBelt({2, 2});

        // Left belt at {2, 2}
        BuildBelt({2, 2}, Orientation::left);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({3, 2}, Orientation::left), CapId(proto::LineCapOrientation::left_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({1, 2}, Orientation::right), CapId(proto::LineCapOrientation::left_end));
    }

    TEST_F(ConveyorCapTest, StraightLineOnlyCapsEnds) {
        // > > > at {1, 2}, {2, 2}, {3, 2}
        BuildBelt({1, 2}, Orientation::right);
        BuildBelt({2, 2}, Orientation::right);
        BuildBelt({3, 2}, Orientation::right);

        EXPECT_EQ(world_.GetBeltCapTexCoordId({0, 2}, Orientation::right),
                  CapId(proto::LineCapOrientation::right_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({1, 2}, Orientation::right), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({1, 2}, Orientation::left), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::right), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::left), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({3, 2}, Orientation::left), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({4, 2}, Orientation::left), CapId(proto::LineCapOrientation::right_end));

        // Removing middle belt restores caps on {2, 2} for both sides
        RemoveBelt({2, 2});
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::left), CapId(proto::LineCapOrientation::right_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::right),
                  CapId(proto::LineCapOrientation::right_start));
    }

    TEST_F(ConveyorCapTest, CornerBeltHasNoStartCapBehindAndStraightTogglesIt) {
        //   ^  {2, 2}
        // >    {1, 2}
        BuildBelt({1, 2}, Orientation::right);
        BuildBelt({2, 2}, Orientation::up);

        // {2, 2} is left_up corner: no start cap at {2, 3}, yes end cap at {2, 1}
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 1}, Orientation::down), CapId(proto::LineCapOrientation::up_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::left), 0);

        // Adding < at {3, 2} makes {2, 2} a T-junction (straight up), so {2, 3} gains up_start cap
        BuildBelt({3, 2}, Orientation::left);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), CapId(proto::LineCapOrientation::up_start));

        // Removing {3, 2} reverts {2, 2} back to corner, removing up_start cap from {2, 3}
        RemoveBelt({3, 2});
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 3}, Orientation::up), 0);
    }

    TEST_F(ConveyorCapTest, FourCapsOnSingleEmptyTileAndUnderNonConveyor) {
        // 4 belts pointing into {2, 2} from all 4 directions
        BuildBelt({2, 1}, Orientation::down);
        BuildBelt({3, 2}, Orientation::left);
        BuildBelt({2, 3}, Orientation::up);
        BuildBelt({1, 2}, Orientation::right);

        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::up), CapId(proto::LineCapOrientation::down_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::right), CapId(proto::LineCapOrientation::left_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::down), CapId(proto::LineCapOrientation::up_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::left), CapId(proto::LineCapOrientation::right_end));

        // Non-conveyor entity on {2, 2} preserves caps underneath it
        proto::ContainerEntity chest;
        TestSetupContainer(world_, {2, 2}, Orientation::up, chest);
        ConveyorUpdateTileCaps(world_, {2, 2});
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::up), CapId(proto::LineCapOrientation::down_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::right), CapId(proto::LineCapOrientation::left_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::down), CapId(proto::LineCapOrientation::up_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({2, 2}, Orientation::left), CapId(proto::LineCapOrientation::right_end));
    }

    TEST_F(ConveyorCapTest, CrossChunkBoundary) {
        EmplaceLandChunk({1, 0});

        BuildBelt({31, 5}, Orientation::right);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({30, 5}, Orientation::right),
                  CapId(proto::LineCapOrientation::right_start));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({32, 5}, Orientation::left),
                  CapId(proto::LineCapOrientation::right_end));

        BuildBelt({32, 5}, Orientation::right);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({32, 5}, Orientation::left), 0);
        EXPECT_EQ(world_.GetBeltCapTexCoordId({33, 5}, Orientation::left),
                  CapId(proto::LineCapOrientation::right_end));

        RemoveBelt({32, 5});
        EXPECT_EQ(world_.GetBeltCapTexCoordId({32, 5}, Orientation::left),
                  CapId(proto::LineCapOrientation::right_end));
        EXPECT_EQ(world_.GetBeltCapTexCoordId({33, 5}, Orientation::left), 0);
    }
} // namespace jactorio::game