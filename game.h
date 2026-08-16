#ifndef GAME_H
#define GAME_H
#include <complex>
#include "geometry.h"
#include "vulkan/primitive.hpp"
#include "vulkan/framework.hpp"
#include "exprtk/exprtk_complex_adaptor.hpp"
#include "exprtk/exprtk.hpp"
#define STEP(RANGE) (0.01f * RANGE)
#ifndef MAXBYTE
#define MAXBYTE 0xff
#endif
#ifndef M_E
#define M_E 2.7182818284590452354
#endif
#define MAP_WIDTH 10u
#define MAP_HEIGHT MAP_WIDTH
#define MAP_DEPTH MAP_HEIGHT
#define MAP_HYPER MAP_DEPTH
//该宏作用:如果val比alignment小，则返回alignment，否则如果val大于alignment但小于alignment*2则返回alignment*2以此类推
#define ALIGN(val, alignment)((val + alignment - 1) & ~(alignment - 1))
#define ROW_COLUMN_TO_INDEX(ROW_INDEX, COLUMN_INDEX, COLUMN)((ROW_INDEX) * (COLUMN) + (COLUMN_INDEX))
#define DEPTH_ROW_COLUMN_TO_INDEX(DEPTH_INDEX, ROW_INDEX, COLUMN_INDEX, ROW, COLUMN)((DEPTH_INDEX) * (ROW) * (COLUMN) + ROW_COLUMN_TO_INDEX(ROW_INDEX, COLUMN_INDEX, COLUMN))
#define HYPER_DEPTH_ROW_COLUMN_TO_INDEX(HYPER_INDEX, DEPTH_INDEX, ROW_INDEX, COLUMN_INDEX, DEPTH, ROW, COLUMN)((HYPER_INDEX) * (DEPTH) * (ROW) * (COLUMN) + DEPTH_ROW_COLUMN_TO_INDEX(DEPTH_INDEX, ROW_INDEX, COLUMN_INDEX, ROW, COLUMN))
enum class Map_Type{
    Empty,
    Marks,
    Ban,
    history
};
enum class GameMode{
    Local,
    Loop
};
class Game{
    struct{
        vulkan::Buffer grid;
        vulkan::Buffer marks;
        vulkan::Buffer select;
    }uniform;
    Grid mGrid;
    GameMode mMode;
    Tesseract mTesseract;
    glm::uvec4 mSelectPos;
    uint32_t mBanCount = 1;
    uint32_t mMarksCount = 1;

    cmplx::complex_t a, ib, z;

    vulkan::Primitive mFunction;
    std::vector<glm::vec4>mBanPos;
    std::vector<glm::vec4>mMarksPos;
    std::vector<glm::vec4>mFunctionPos;
    vk::DescriptorSetLayout mSetLayout;
    std::vector<vk::DescriptorSet>descriptorSet;

    exprtk::parser<cmplx::complex_t>mParser;
    exprtk::expression<cmplx::complex_t>mExpression;
    exprtk::symbol_table<cmplx::complex_t>mSymbol_table;

    Map_Type mMap[MAP_WIDTH][MAP_HEIGHT][MAP_DEPTH][MAP_HYPER];

    void CreateUniform(const vulkan::Device&device);

    void initializeExprtk();

    void SetHistroy();

    void SetupDescriptorSetLayout(vk::Device device);
    void UpdateDescriptorSetLayout(vk::Device device, const vulkan::Pool&pool);
public:
    Game(/* args */);
    ~Game();
    void ClearMapType();
    void Cleanup(const vulkan::Device&device);
    
    int32_t Done();

    void Draw(vk::CommandBuffer command, vk::PipelineLayout layout);
    void DrawGrid(vk::CommandBuffer command, vk::PipelineLayout layout);
    void DrawEdge(vk::CommandBuffer command, vk::PipelineLayout layout);

    uint32_t GetMapTypeCount(Map_Type type)const noexcept;

    bool Next();
    
    void ResetMap();
    void RandTarget();

    void Setup(const vulkan::Device &device, vk::Queue graphics, const vulkan::Pool &pool);
    std::string SetFunction(const vulkan::Device &device, const std::string&funStr, vk::Queue graphics, const vulkan::Pool &pool);

    void UpdateUniform(const vulkan::Device&device, const mglm::mat5&rotate);

    // auto GetBanCount()const noexcept{
    //     return mBanCount;
    // }
    // auto GetMarksCount()const noexcept{
    //     return mMarksCount;
    // }
    auto GetMarksPos()const noexcept{
        return mMarksPos;
    }
    auto GetBanPos()const noexcept{
        return mBanPos;
    }
    auto GetGameMode()const noexcept{
        return mMode;
    }
    auto GetSelectPos()const noexcept{
        return mSelectPos;
    }
    auto GetDestriptorSetLayout()const noexcept{
        return mSetLayout;
    }
    void MoveSelect(uint32_t dx, uint32_t dy, uint32_t dz, uint32_t dw){
        mSelectPos.x = glm::clamp(mSelectPos.x + dx, 0u, MAP_WIDTH - 1);
        mSelectPos.y = glm::clamp(mSelectPos.y + dy, 0u, MAP_HEIGHT - 1);
        mSelectPos.z = glm::clamp(mSelectPos.z + dz, 0u, MAP_DEPTH - 1);
        mSelectPos.w = glm::clamp(mSelectPos.w + dw, 0u, MAP_HYPER - 1);
    }
    bool Ready()const noexcept{
        return GetMapTypeCount(Map_Type::Marks) >= mMarksCount && GetMapTypeCount(Map_Type::Ban) >= mBanCount;
    }
    void SetGameMode(GameMode mode){
        mMode = mode;
    }
    bool SetMap(Map_Type type){
        if(mMap[mSelectPos.x][mSelectPos.y][mSelectPos.z][mSelectPos.w] == Map_Type::Empty){
            mMap[mSelectPos.x][mSelectPos.y][mSelectPos.z][mSelectPos.w] = type;
            return true;
        }
        return false;
    }
    bool SetMap(){
        if(GetMapTypeCount(Map_Type::Marks) < mMarksCount){
            return SetMap(Map_Type::Marks);
        }
        else if(GetMapTypeCount(Map_Type::Ban) < mBanCount){
            return SetMap(Map_Type::Ban);
        }
        return false;
    }
    void SetBanCount(uint32_t count){
        mBanCount = count;
    }
    void SetMarksCount(uint32_t count){
        mMarksCount = count;
    }
};
#endif