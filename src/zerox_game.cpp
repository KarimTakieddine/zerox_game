#include <zerox_audio.h>
#include <zerox_command_buffer.h>
#include <zerox_entity_section.h>
#include <zerox_texture.h>

#include "zerox_game.h"
#include "zerox_game_globals.h"
#include "zerox_game_logic.h"
#include "zerox_game_transform.h"

#include "zerox_game_memory_reader.hpp"

namespace
{
    struct PixelRegion
    {
        unsigned int x      { 0 };
        unsigned int y      { 0 };
        unsigned int width  { 0 };
        unsigned int height { 0 };
    };

    using ZeroXGame::Animation;
    using ZeroXGame::AnimationFlags;
    using ZeroXGame::AnimationFrame;

    using namespace ZeroXBridge;

    Animation* allocateAnimations(ZeroXGame::GameAllocator* allocator, usize count)
    {
        allocator->requestMemory<uint64_t>(static_cast<uint64_t>(count));
        return allocator->requestMemoryArray<Animation>(count);
    }

    void allocateFrames(ZeroXGame::GameAllocator* allocator, Animation* animation, const PixelRegion& sampleRegion, const PixelRegion& animationRegion, unsigned int frameWidth, unsigned int frameHeight)
    {
        const unsigned int columnCount  { animationRegion.width / frameWidth };
        const unsigned int rowCount     { animationRegion.height / frameHeight };

        const usize frameCount = static_cast<usize>(rowCount) * columnCount;

        auto* frames = allocator->requestMemoryArray<AnimationFrame>(frameCount);

        const glm::vec2 uvScale = {
            static_cast<float>(frameWidth) / sampleRegion.width,
            static_cast<float>(frameHeight) / sampleRegion.height
        };

        const glm::vec2 uvOffset = {
            static_cast<float>(animationRegion.x) / sampleRegion.width,
            static_cast<float>(animationRegion.y) / sampleRegion.height
        };

        for (unsigned int row = 0; row < rowCount; ++row)
        {
            for (unsigned int column = 0; column < columnCount; ++column)
            {
                const usize flattenedIndex = static_cast<usize>(row * columnCount) + column;

                *(frames + flattenedIndex) = {
                    .uvScale    = uvScale,
                    .uvOffset   = uvOffset + glm::vec2{ column * uvScale.x, row * uvScale.y }
                };
            }
        }

        animation->frames       = frames;
        animation->frameCount   = frameCount;
    }
}

namespace ZeroXGame
{
    void setEngineFunctions(const ZeroXBridge::EngineFunctions* engineFunctions)
    {
        globalEngineFunctions = engineFunctions;
    }

    ZeroXBridge::GameContext initializeGame(GameAllocator* allocator, const ZeroXBridge::EngineFunctions* engineFunctions)
    {
        if (!allocator || !engineFunctions)
        {
            return { };
        }

        setEngineFunctions(engineFunctions);

        if (!ZeroXBridge::isValid(globalEngineFunctions))
        {
            return { };
        }

        usize textureIndex{ 0 };

        ZeroXBridge::CommandBuffer commandBuffer;

        std::vector<ZeroXBridge::Command>& commands = commandBuffer.commands;

        constexpr const char* megaTextureFile = "../../../textures/the_mega_texture.png";

        ZeroXBridge::Command uploadMegaTexture{ .type = ZeroXBridge::CommandType::UPLOAD_TEXTURE };
        std::vector<std::byte>& uploadMegaTextureData = uploadMegaTexture.paramData;
        uploadMegaTextureData.resize(39 + sizeof(usize) + sizeof(ZeroXBridge::Texture));

        std::memcpy(uploadMegaTextureData.data(), megaTextureFile, 38);
        std::memcpy(uploadMegaTextureData.data() + 39, &textureIndex, sizeof(usize));
        const ZeroXBridge::Texture theMegaTexture = {
            .width      = 1024,
            .height     = 1024,
            .format     = ZeroXBridge::TextureFormat::RGBA,
            .wrapModeS  = ZeroXBridge::TextureWrapMode::CLAMP_TO_EDGE,
            .wrapModeT  = ZeroXBridge::TextureWrapMode::CLAMP_TO_EDGE,
            .minFilter  = ZeroXBridge::TextureFilter::NEAREST,
            .magFilter  = ZeroXBridge::TextureFilter::NEAREST
        };
        std::memcpy(uploadMegaTextureData.data() + 39 + sizeof(usize), &theMegaTexture, sizeof(ZeroXBridge::Texture));
        
        commands.push_back(uploadMegaTexture);

        ++textureIndex;

        constexpr usize backgroundTextureCount{ 2 };

        constexpr const char* textureArrayFiles[backgroundTextureCount] = {
            "../../../textures/test_background_0.png",
            "../../../textures/test_background_1.png"
        };

        const ZeroXBridge::Texture backgroundTexture = {
            .width		= 1920,
			.height		= 1080,
            .format     = ZeroXBridge::TextureFormat::RGBA,
			.wrapModeS	= ZeroXBridge::TextureWrapMode::REPEAT,
			.wrapModeT	= ZeroXBridge::TextureWrapMode::REPEAT,
			.minFilter	= ZeroXBridge::TextureFilter::LINEAR,
			.magFilter	= ZeroXBridge::TextureFilter::LINEAR
        };

        ZeroXBridge::Command uploadTextureArray{ .type = ZeroXBridge::CommandType::UPLOAD_TEXTURE_ARRAY };
        std::vector<std::byte>& uploadTextureArrayData = uploadTextureArray.paramData;
        uploadTextureArrayData.resize(2 * sizeof(usize) + sizeof(ZeroXBridge::Texture) + 80);

        std::memcpy(uploadTextureArrayData.data(), &textureIndex, sizeof(usize));
        std::memcpy(uploadTextureArrayData.data() + sizeof(usize), &backgroundTextureCount, sizeof(usize));
        std::memcpy(uploadTextureArrayData.data() + 2 * sizeof(usize), &backgroundTexture, sizeof(ZeroXBridge::Texture));
        std::memcpy(uploadTextureArrayData.data() + 2 * sizeof(usize) + sizeof(ZeroXBridge::Texture), textureArrayFiles[0], 39);
        std::memcpy(uploadTextureArrayData.data() + 2 * sizeof(usize) + sizeof(ZeroXBridge::Texture) + 40, textureArrayFiles[1], 39);

        commands.push_back(uploadTextureArray);

        engineFunctions->submitRenderCommands(engineFunctions->handle, commands.data(), commands.size());

        ZeroXBridge::AudioSound characterJumpSound{
            .type   = ZeroXBridge::SoundType::SOUND_EFFECT,
            .flags  = ZeroXBridge::SoundFlags::NONE
        };
        engineFunctions->allocateAudio(engineFunctions->handle, "../../../audio/character_jump.mp3", &characterJumpSound);

        allocator->requestMemory<MemoryHeader>(MemoryHeader{ .count = 1, .type = MemoryType::INPUT, .size = sizeof(ZeroXBridge::Input) });
        auto* input = allocator->requestMemoryArray<ZeroXBridge::Input>(1);

        allocator->requestMemory<MemoryHeader>(MemoryHeader{ .count = 1, .type = static_cast<MemoryType>(GameMemoryType::LEVEL), .size = sizeof(LevelView) });
        auto* levels = allocator->requestMemoryArray<LevelView>(1);

        const usize animationCount{ 5 };
        allocator->requestMemory<MemoryHeader>(MemoryHeader{ .count = static_cast<uint32_t>(animationCount), .type = static_cast<MemoryType>(GameMemoryType::ANIMATION), .size = sizeof(Animation)});
        auto* animations = allocator->requestMemoryArray<Animation>(animationCount);

        // Build level(s):

        auto configureTransform = [](ZeroXBridge::Transform2D& transform, const glm::vec2& position = { 0.0f, 0.0f }, const glm::vec2& localScale = { 1.0f, 1.0f }) -> void {
            transform.translation   = position;
            transform.scale         = localScale;
        };

        auto configureCollider = [](Collider2D& collider, const glm::vec2& size = { 1.0f, 1.0f }, const glm::vec2& normal = { 0.0f, 0.0f }) -> void {
            collider.size   = size;
            collider.normal = normal;
        };

        auto configureMaterial = [](ZeroXBridge::Material& material, const glm::vec2& uvScale = { 1.0f, 1.0f }, const glm::vec2& uvOffset = { 0.0f, 0.0f }, uint64_t tileSizeX = 1, uint64_t tileSizeY = 1) -> void {
            material.uvScale    = uvScale;
            material.uvOffset   = uvOffset;
            material.tileSize   = { tileSizeX, tileSizeY };
        };

            // -> Configure background(s):

        constexpr usize backgroundCount{ 2 };
        auto* backgrounds = allocator->requestMemoryArray<Background>(backgroundCount);

        configureTransform(backgrounds[0].entity.renderEntity.transform, { 0.0f, 0.0f }, { 33.0f, 16.875f });
        backgrounds[0].entity.renderEntity.layer    = 1;
        backgrounds[0].scrollSpeed                  = { -0.0375f, 0.0f };

        configureTransform(backgrounds[1].entity.renderEntity.transform, { 0.0f, 0.0f }, { 33.0f, 16.875f });
        backgrounds[1].entity.renderEntity.layer    = 0;
        backgrounds[1].scrollSpeed                  = { 0.0625f, 0.0f };

            // -> Configure obstacle(s):

        constexpr usize obstacleCount{ 4 };
        auto* obstacles = allocator->requestMemoryArray<Obstacle>(obstacleCount);

        configureTransform(obstacles[0].gameEntity.renderEntity.transform, { -15.25f, 0.0f }, { 1.0f, 18.0f });
        configureCollider(obstacles[0].collider, { 1.0f, 18.0f }, { 1.0f, 0.0f });
        configureMaterial(obstacles[0].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.125f, 0.9375f }, 1, 18);

        configureTransform(obstacles[1].gameEntity.renderEntity.transform, { 15.25f, 0.0f }, { 1.0f, 18.0f });
        configureCollider(obstacles[1].collider, { 1.0f, 18.0f }, { -1.0f, 0.0f });
        configureMaterial(obstacles[1].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.125f, 0.9375f }, 1, 18);

        configureTransform(obstacles[2].gameEntity.renderEntity.transform, { 0.0f, -8.0f }, { 32.0f, 1.0f });
        configureCollider(obstacles[2].collider, { 32.0f, 1.0f }, { 0.0f, 1.0f });
        configureMaterial(obstacles[2].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.9375f }, 16);

        configureTransform(obstacles[3].gameEntity.renderEntity.transform, { 0.0f, 8.0f }, { 32.0f, 1.0f });
        configureCollider(obstacles[3].collider, { 32.0f, 1.0f }, { 0.0f, -1.0f });
        configureMaterial(obstacles[3].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0625f, 0.9375f }, 16);

            // -> Configure moving platforms(s):

        constexpr usize movingPlatformCount{ 1 };
        auto* movingPlatforms = allocator->requestMemoryArray<MovingPlatform>(movingPlatformCount);

        configureTransform(movingPlatforms[0].obstacle.gameEntity.renderEntity.transform, { -6.0f, 2.0f }, { 4.0f, 1.0f });
        configureCollider(movingPlatforms[0].obstacle.collider, { 4.0f, 1.0f }, { 0.0f, 1.0f });
        configureMaterial(movingPlatforms[0].obstacle.gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.9375f }, 2);

        movingPlatforms[0].switchTime   = 8.0f;
        movingPlatforms[0].velocity     = { -0.0f, -1.5f };

            // -> Configure skull(s):
        
        constexpr usize skullCount{ 4 };
        auto* skulls = allocator->requestMemoryArray<Skull>(skullCount);

        skulls[0].gameEntity.renderEntity.transform.translation = { 3.0f, 0.0f };
        configureMaterial(skulls[0].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.1875f });

        skulls[1].gameEntity.renderEntity.transform.translation = { 6.0f, 0.0f };
        configureMaterial(skulls[1].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.1875f });

        skulls[2].gameEntity.renderEntity.transform.translation = { 9.0f, 0.0f };
        configureMaterial(skulls[2].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.1875f });

        skulls[3].gameEntity.renderEntity.transform.translation = { 12.0f, 0.0f };
        configureMaterial(skulls[3].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.1875f });

            // -> Configure Mouns(s):

        constexpr usize mounsCount{ 1 };
        auto* mounsList = allocator->requestMemoryArray<Mouns>(mounsCount);

        mounsList[0].gameEntity.renderEntity.transform.translation = { 7.0f, -4.0f };
        configureMaterial(mounsList[0].gameEntity.renderEntity.material, { 0.0625f, 0.0625f }, { 0.0f, 0.125f });

            // -> Configure Player(s):

        constexpr usize playerCount{ 1 };
        auto* players = allocator->requestMemoryArray<Player>(playerCount);

        players[0].gameEntity.renderEntity.transform.translation    = { 0.0f, 0.0f };
        players[0].gameEntity.renderEntity.material.uvScale         = { 0.0625f, 0.0625f };

        levels->backgrounds     = std::span<Background>(backgrounds, backgroundCount);
        levels->obstacles       = std::span<Obstacle>(obstacles, obstacleCount);
        levels->movingPlatforms = std::span<MovingPlatform>(movingPlatforms, movingPlatformCount);
        levels->skulls          = std::span<Skull>(skulls, skullCount);
        levels->mounsList       = std::span<Mouns>(mounsList, mounsCount);
        levels->players         = std::span<Player>(players, playerCount);

            // -> Configure Animations(s):

        ::allocateFrames(allocator, animations, { .x = 0, .y = 0, .width = 1024, .height = 1024 }, { .x = 0, .y = 64, .width = 512, .height = 64 }, 64, 64);
        ::allocateFrames(allocator, animations + 1, { .x = 0, .y = 0, .width = 1024, .height = 1024 }, { .x = 832, .y = 0, .width = 192, .height = 64 }, 64, 64);
        ::allocateFrames(allocator, animations + 2, { .x = 0, .y = 0, .width = 1024, .height = 1024 }, { .x = 320, .y = 0, .width = 320, .height = 64 }, 64, 64);
        ::allocateFrames(allocator, animations + 3, { .x = 0, .y = 0, .width = 1024, .height = 1024 }, { .x = 640, .y = 0, .width = 196, .height = 64 }, 64, 64);
        ::allocateFrames(allocator, animations + 4, { .x = 0, .y = 0, .width = 1024, .height = 1024 }, { .x = 0, .y = 0, .width = 320, .height = 64 }, 64, 64);

        return { .input = input };
    }

    bool loadLevel(const ZeroXBridge::GameContext* context, GameAllocator* allocator, usize index)
    {
        if (!globalEngineFunctions || !ZeroXBridge::isValid(globalEngineFunctions))
        {
            return false;
        }

        const GameMemoryView gameMemoryView = readGameMemory(reinterpret_cast<unsigned char*>(allocator->peek()));
        const usize reservedByteSize        = getReservedByteSize(gameMemoryView);

        allocator->free(allocator->getLiveSizeInBytes() - reservedByteSize);

        const auto levels = gameMemoryView.levels;
        if (index >= levels.size())
        {
            return 0;
        }

        const auto* level = gameMemoryView.levels.data() + index;

        // Load live level:

        allocator->requestMemory<MemoryHeader>(MemoryHeader{ .count = 1, .type = static_cast<MemoryType>(GameMemoryType::LEVEL), .size = sizeof(LevelView) });
        auto* liveLevel = allocator->requestMemoryArray<LevelView>(1);

        auto resetPhysics = [](const ZeroXBridge::Transform2D& transform, PhysicsState& state) -> void {
            state.currentPosition = transform.translation;
            state.lastPosition    = state.currentPosition;
        };

        const auto levelBackgrounds     = level->backgrounds;
        const usize backgroundCount    = levelBackgrounds.size();

        auto* liveBackgrounds = allocator->requestMemoryArray<Background>(backgroundCount);
        for (usize i = 0; i < backgroundCount; ++i)
        {
            Background* liveBackground  = liveBackgrounds + i;
            *(liveBackground)           = *(levelBackgrounds.data() + i);

            resetPhysics(liveBackground->entity.renderEntity.transform, liveBackground->entity.physicsState);
        }

        const auto levelObstacles   = level->obstacles;
        const usize obstacleCount  = levelObstacles.size();

        auto* liveObstacles = allocator->requestMemoryArray<Obstacle>(obstacleCount);
        for (usize i = 0; i < obstacleCount; ++i)
        {
            Obstacle* liveObstacle  = liveObstacles + i;
            *(liveObstacle)         = *(levelObstacles.data() + i);

            resetPhysics(liveObstacle->gameEntity.renderEntity.transform, liveObstacle->gameEntity.physicsState);
        }

        const auto levelMovingPlatforms     = level->movingPlatforms;
        const usize movingPlatformCount    = levelMovingPlatforms.size();

        auto* liveMovingPlatforms = allocator->requestMemoryArray<MovingPlatform>(movingPlatformCount);
        for (usize i = 0; i < movingPlatformCount; ++i)
        {
            MovingPlatform* liveMovingPlatform  = liveMovingPlatforms + i;
            *(liveMovingPlatform)               = *(levelMovingPlatforms.data() + i);

            resetPhysics(liveMovingPlatform->obstacle.gameEntity.renderEntity.transform, liveMovingPlatform->obstacle.gameEntity.physicsState);
        }

        const auto levelSkulls  = level->skulls;
        const usize skullCount = levelSkulls.size();

        auto* liveSkulls = allocator->requestMemoryArray<Skull>(skullCount);
        for (usize i = 0; i < skullCount; ++i)
        {
            Skull* liveSkull    = liveSkulls + i;
            *(liveSkull)        = *(levelSkulls.data() + i);

            resetPhysics(liveSkull->gameEntity.renderEntity.transform, liveSkull->gameEntity.physicsState);
        }

        const auto levelMouns   = level->mounsList;
        const usize mounsCount = levelMouns.size();

        auto* liveMouns = allocator->requestMemoryArray<Mouns>(mounsCount);
        for (usize i = 0; i < mounsCount; ++i)
        {
            Mouns* mouns    = liveMouns + i;
            *(mouns)        = *(levelMouns.data() + i);

            resetPhysics(mouns->gameEntity.renderEntity.transform, mouns->gameEntity.physicsState);
        }

        const auto levelPlayers     = level->players;
        const usize playerCount    = levelPlayers.size();

        auto* livePlayers = allocator->requestMemoryArray<Player>(playerCount);

        liveLevel->backgrounds      = { liveBackgrounds, backgroundCount };
        liveLevel->obstacles        = { liveObstacles, obstacleCount };
        liveLevel->movingPlatforms  = { liveMovingPlatforms, movingPlatformCount };
        liveLevel->skulls           = { liveSkulls, skullCount };
        liveLevel->mounsList        = { liveMouns, mounsCount };
        liveLevel->players          = { livePlayers, playerCount };

        const usize colliderCount = obstacleCount + movingPlatformCount + skullCount + mounsCount + playerCount;
        allocator->requestMemory<MemoryHeader>(MemoryHeader{ .count = static_cast<uint32_t>(colliderCount), .type = static_cast<MemoryType>(GameMemoryType::COLLIDER_ENTITY), .size = sizeof(Collider2DEntity) });
        auto* colliderEntities = allocator->requestMemoryArray<Collider2DEntity>(colliderCount);

        // Load collider entities:

        for (usize i = 0; i < obstacleCount; ++i)
        {
            Obstacle* obstacle = liveObstacles + i;

            colliderEntities->collider2D                                = &obstacle->collider;
            colliderEntities->target                                    = &obstacle->gameEntity.renderEntity.transform;
            colliderEntities->gameEntity.renderEntity.material.color    = { 0.0f, 1.0f, 0.0f, 1.0f };

            ++colliderEntities;
        }

        for (usize i = 0; i < movingPlatformCount; ++i)
        {
            MovingPlatform* movingPlatform = liveMovingPlatforms + i;

            colliderEntities->collider2D                                = &movingPlatform->obstacle.collider;
            colliderEntities->target                                    = &movingPlatform->obstacle.gameEntity.renderEntity.transform;
            colliderEntities->gameEntity.renderEntity.material.color    = { 0.0f, 1.0f, 0.0f, 1.0f };

            ++colliderEntities;
        }

        for (usize i = 0; i < skullCount; ++i)
        {
            Skull* skull = liveSkulls + i;

            colliderEntities->collider2D                                = &skull->collider;
            colliderEntities->target                                    = &skull->gameEntity.renderEntity.transform;
            colliderEntities->gameEntity.renderEntity.material.color    = { 0.0f, 1.0f, 0.0f, 1.0f };

            ++colliderEntities;
        }

        for (usize i = 0; i < mounsCount; ++i)
        {
            Mouns* mouns = liveMouns + i;

            colliderEntities->collider2D                                = &mouns->collider;
            colliderEntities->target                                    = &mouns->gameEntity.renderEntity.transform;
            colliderEntities->gameEntity.renderEntity.material.color    = { 0.0f, 1.0f, 0.0f, 1.0f };

            ++colliderEntities;
        }

        for (usize i = 0; i < playerCount; ++i)
        {
            Player* player = livePlayers + i;

            colliderEntities->collider2D                                = &player->collider;
            colliderEntities->target                                    = &player->gameEntity.renderEntity.transform;
            colliderEntities->gameEntity.renderEntity.material.color    = { 0.0f, 1.0f, 0.0f, 1.0f };

            ++colliderEntities;
        }

        // Submit batched entity commands:

        const usize tiledSpriteCount    = obstacleCount + movingPlatformCount;
        const usize spriteCount         = skullCount + mounsCount + playerCount;

        CommandBuffer commandBuffer;

        std::vector<Command>& commands = commandBuffer.commands;
        commands.reserve(4);

        const EntitySectionType backgroundEntityType{ EntitySectionType::BACKGROUND };
        Command allocateBackgroundBatch{ .type = CommandType::ALLOCATE_RENDER_BATCH };
        std::vector<std::byte>& allocateBackgroundBatchData = allocateBackgroundBatch.paramData;
        allocateBackgroundBatchData.resize(sizeof(EntitySectionType) + sizeof(usize));
        std::memcpy(allocateBackgroundBatchData.data(), &backgroundEntityType, sizeof(EntitySectionType));
        std::memcpy(allocateBackgroundBatchData.data() + sizeof(EntitySectionType), &backgroundCount, sizeof(usize));
        commands.push_back(allocateBackgroundBatch);

        const EntitySectionType tiledEntityType{ EntitySectionType::TILED_SPRITE };
        Command allocateTiledBatch{ .type = CommandType::ALLOCATE_RENDER_BATCH };
        std::vector<std::byte>& allocateTiledBatchData = allocateTiledBatch.paramData;
        allocateTiledBatchData.resize(sizeof(EntitySectionType) + sizeof(usize));
        std::memcpy(allocateTiledBatchData.data(), &tiledEntityType, sizeof(EntitySectionType));
        std::memcpy(allocateTiledBatchData.data() + sizeof(EntitySectionType), &tiledSpriteCount, sizeof(usize));
        commands.push_back(allocateTiledBatch);

        const EntitySectionType spriteEntityType{ EntitySectionType::SPRITE };
        Command allocateSpriteBatch{ .type = CommandType::ALLOCATE_RENDER_BATCH };
        std::vector<std::byte>& allocateSpriteBatchData = allocateSpriteBatch.paramData;
        allocateSpriteBatchData.resize(sizeof(EntitySectionType) + sizeof(usize));
        std::memcpy(allocateSpriteBatchData.data(), &spriteEntityType, sizeof(EntitySectionType));
        std::memcpy(allocateSpriteBatchData.data() + sizeof(EntitySectionType), &spriteCount, sizeof(usize));
        commands.push_back(allocateSpriteBatch);

        const EntitySectionType colliderEntityType{ EntitySectionType::COLLIDER };
        Command allocateColliderBatch{ .type = CommandType::ALLOCATE_RENDER_BATCH };
        std::vector<std::byte>& allocateColliderBatchData = allocateColliderBatch.paramData;
        allocateColliderBatchData.resize(sizeof(EntitySectionType) + sizeof(usize));
        std::memcpy(allocateColliderBatchData.data(), &colliderEntityType, sizeof(EntitySectionType));
        std::memcpy(allocateColliderBatchData.data() + sizeof(EntitySectionType), &colliderCount, sizeof(usize));
        commands.push_back(allocateColliderBatch);

        globalEngineFunctions->submitRenderCommands(globalEngineFunctions->handle, commands.data(), commands.size());

        return true;
    }

    void updateGame(GameAllocator* allocator, double deltaTime)
    {
        constexpr double fixedDeltaTime{ 1.0 / 90 };

        auto* allocatorStart = reinterpret_cast<unsigned char*>(allocator->peek());

        const GameMemoryView gameMemory = readGameMemory(allocatorStart);
        double physicsAccumulator{ 0.0f };

        const LiveMemoryView liveMemory = readLiveMemory(allocatorStart + getReservedByteSize(gameMemory));

        step(
            liveMemory,
            gameMemory.input.data(),
            gameMemory.animations.data(),
            deltaTime,
            fixedDeltaTime,
            &physicsAccumulator);

        if (!isValid(globalEngineFunctions))
        {
            return;
        }

        CommandBuffer commandBuffer;
        std::vector<Command>& commands = commandBuffer.commands;

        const auto* levelView = liveMemory.level.data();

        if (!levelView)
        {
            return;
        }

        const auto& backgrounds = levelView->backgrounds;
        for (usize i = 0; i < backgrounds.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex{ 0 };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &i, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(backgrounds.data() + i)->entity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& obstacles = levelView->obstacles;
        for (usize i = 0; i < obstacles.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex{ 1 };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &i, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(obstacles.data() + i)->gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& movingPlatforms = levelView->movingPlatforms;
        for (usize i = 0; i < movingPlatforms.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex  { 1 };
            const usize entityIndex { obstacles.size() + i };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &entityIndex, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(movingPlatforms.data() + i)->obstacle.gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& skulls = levelView->skulls;
        for (usize i = 0; i < skulls.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex{ 2 };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &i, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(skulls.data() + i)->gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& mouns = levelView->mounsList;
        for (usize i = 0; i < mouns.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex  { 2 };
            const usize entityIndex { skulls.size() + i };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &entityIndex, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(mouns.data() + i)->gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& players = levelView->players;
        for (usize i = 0; i < players.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex  { 2 };
            const usize entityIndex { skulls.size() + mouns.size() + i };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &entityIndex, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(players.data() + i)->gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        const auto& colliderEntities = liveMemory.colliderEntities;
        for (usize i = 0; i < colliderEntities.size(); ++i)
        {
            Command command{ .type = CommandType::UPDATE_RENDER_ENTITY_2D };

            std::vector<std::byte>& commandData = command.paramData;
            commandData.resize(2 * sizeof(usize) + sizeof(RenderEntity2D));

            const usize batchIndex{ 3 };
            std::memcpy(commandData.data(), &batchIndex, sizeof(usize));
            std::memcpy(commandData.data() + sizeof(usize), &i, sizeof(usize));
            std::memcpy(commandData.data() + 2 * sizeof(usize), &(colliderEntities.data() + i)->gameEntity.renderEntity, sizeof(RenderEntity2D));

            commands.push_back(command);
        }

        globalEngineFunctions->submitRenderCommands(globalEngineFunctions->handle, commands.data(), commands.size());
    }
}