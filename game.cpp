#include "game.h"
#include "transform.hpp"
#include <iostream>
void Game::CreateUniform(const vulkan::Device &device){
    VkPhysicalDeviceProperties properties = device.GetPhysicalDeviceProperties();
    int32_t minUniformBufferOffset = ALIGN(sizeof(float) * 25, properties.limits.minUniformBufferOffsetAlignment);
    uniform.grid.Create(device, minUniformBufferOffset, vk::BufferUsageFlagBits::eStorageBuffer, vma::MemoryUsage::eCpuToGpu);
    uniform.select.Create(device, minUniformBufferOffset, vk::BufferUsageFlagBits::eStorageBuffer, vma::MemoryUsage::eCpuToGpu);
    uniform.marks.Create(device, minUniformBufferOffset, MAP_WIDTH * MAP_HEIGHT * MAP_DEPTH * MAP_HYPER, vk::BufferUsageFlagBits::eStorageBuffer, vma::MemoryUsage::eCpuToGpu);
    mglm::mat5 model = mglm::mat5(1.0f);
    uniform.grid.UpdateData(device, model.data);
}
void Game::initializeExprtk(){
    mSymbol_table.add_variable("z", z);
    mSymbol_table.add_variable("x", a);
    mSymbol_table.add_variable("yi", ib);
    mSymbol_table.add_variable("iy", ib);
    mSymbol_table.add_variable("a", a);
    mSymbol_table.add_variable("bi", ib);
    mSymbol_table.add_variable("ib", ib);
    mSymbol_table.add_constant("i", cmplx::complex_t(0, 1));
    mSymbol_table.add_constant("j", cmplx::complex_t(0, 1));
    mSymbol_table.add_constant("e", cmplx::complex_t(M_E, 0));
    mSymbol_table.add_constant("pi", cmplx::complex_t(M_PI, 0));
    mSymbol_table.add_constant("inf", cmplx::complex_t(INFINITY, 0));
    mSymbol_table.add_constant("epsilon", cmplx::complex_t(DBL_EPSILON, 0));
    if(!mExpression.register_symbol_table(mSymbol_table)){
        spdlog::error("in function {}:failed to register symbol", __FUNCTION__);
    }
}
void Game::SetHistroy(){
    const int CELLS_PER_DIM = MAP_WIDTH;
    for (int iw = 0; iw < CELLS_PER_DIM; ++iw) {
        for (int iz = 0; iz < CELLS_PER_DIM; ++iz) {
            for (int iy = 0; iy < CELLS_PER_DIM; ++iy) {
                for (int ix = 0; ix < CELLS_PER_DIM; ++ix) {
                    if(mMap[ix][iy][iz][iw] == Map_Type::Ban || mMap[ix][iy][iz][iw] == Map_Type::Marks){
                        mMap[ix][iy][iz][iw] = Map_Type::history;
                    }
                }
            }
        }
    }
}
void Game::SetupDescriptorSetLayout(vk::Device device){
    std::array bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBufferDynamic, 1, vk::ShaderStageFlagBits::eVertex)
    };
    mSetLayout = device.createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo({}, bindings));
}
void Game::UpdateDescriptorSetLayout(vk::Device device, const vulkan::Pool&pool){
    descriptorSet  = pool.AllocateDescriptorSets(device, {mSetLayout, mSetLayout, mSetLayout});
    std::vector bindings = {
        vk::DescriptorSetLayoutBinding(0, vk::DescriptorType::eStorageBufferDynamic, 1, vk::ShaderStageFlagBits::eVertex)
    };
    vulkan::framework::UpdateDescriptorSets(device, bindings, {uniform.grid}, descriptorSet[0]);
    vulkan::framework::UpdateDescriptorSets(device, bindings, {uniform.marks}, descriptorSet[1]);
    vulkan::framework::UpdateDescriptorSets(device, bindings, {uniform.select}, descriptorSet[2]);
}
//闯关模式?随机超立方体位置?
void Game::UpdateUniform(const vulkan::Device &device, const mglm::mat5&rotate){
    mglm::mat5 model;
    
    const int CELLS_PER_DIM = MAP_WIDTH;
    const float GRID_TOTAL_SIZE = 10.0f;
    const float cubeSize = GRID_TOTAL_SIZE / CELLS_PER_DIM;
    const float offset = (CELLS_PER_DIM - 1) / 2.0f * cubeSize;
    
    const mglm::mat5 scale = mglm::scale(mglm::mat5(1.0f), mglm::vec4(cubeSize));
    uniform.grid.UpdateData(device, &rotate);
    
    model = mglm::translate(rotate, mglm::vec4(mSelectPos.x - offset, mSelectPos.y - offset, mSelectPos.z - offset, mSelectPos.w - offset)) * scale;
    uniform.select.UpdateData(device, &model);
    mBanPos.clear();
    mMarksPos.clear();
    for (int iw = 0; iw < CELLS_PER_DIM; ++iw) {
        for (int iz = 0; iz < CELLS_PER_DIM; ++iz) {
            for (int iy = 0; iy < CELLS_PER_DIM; ++iy) {
                for (int ix = 0; ix < CELLS_PER_DIM; ++ix) {
                    const uint32_t i = HYPER_DEPTH_ROW_COLUMN_TO_INDEX(iw, iz, iy, ix, MAP_DEPTH, MAP_HEIGHT, MAP_WIDTH);
                    const glm::vec4 pos = glm::vec4(ix - offset, iy - offset, iz - offset, iw - offset);
                    if(mMap[ix][iy][iz][iw] != Map_Type::Empty){
                        if(mMap[ix][iy][iz][iw] == Map_Type::Marks)
                            mMarksPos.push_back(pos);
                        else if(mMap[ix][iy][iz][iw] == Map_Type::Ban)
                            mBanPos.push_back(pos);
                        model = mglm::translate(rotate, mglm::vec4(pos.x, pos.y, pos.z, pos.w)) * scale;
                        uniform.marks.UpdateData(device, &model, i * uniform.marks.GetSize());
                    }
                    else{
                        model = mglm::translate(mglm::mat5(1.0f), mglm::vec4(1000));
                        uniform.marks.UpdateData(device, &model, i * uniform.marks.GetSize());
                    }
                }
            }
        }
    }
}

Game::Game(/* args */){
}

Game::~Game(){
}
void Game::ClearMapType(){
    mBanPos.clear();
    mMarksPos.clear();
    mFunctionPos.clear();
    mFunction.SetIndexCount(0);
    mFunction.SetVertexCount(0);
}
void Game::Cleanup(const vulkan::Device &device){
    mGrid.Cleanup(device);
    mFunction.Destroy(device);
    mTesseract.Cleanup(device);
    device.GetDevice().destroyDescriptorSetLayout(mSetLayout);
}
int32_t Game::Done(){
    if (mFunctionPos.empty() || mMarksPos.empty())
        return false;

    const float halfSize = 0.5f;// 超立方体半边长
    uint32_t COUNT = static_cast<uint32_t>(std::sqrt(mFunctionPos.size()));
    bool hasGridEdges = (COUNT > 1 && COUNT * COUNT == mFunctionPos.size());

    auto pointInHypercube = [&](const glm::vec4& p, const glm::vec4& c) -> bool {
        return glm::all(glm::lessThanEqual(glm::abs(p - c), glm::vec4(halfSize)));
    };

    auto segmentIntersectsHypercube = [&](const glm::vec4& a, const glm::vec4& b,
                                          const glm::vec4& c) -> bool {
        if (pointInHypercube(a, c) || pointInHypercube(b, c))
            return true;

        glm::vec4 dir  = b - a;
        glm::vec4 minB = c - glm::vec4(halfSize);
        glm::vec4 maxB = c + glm::vec4(halfSize);

        float tmin = 0.0f;
        float tmax = 1.0f;

        for (int i = 0; i < 4; ++i) {
            if (std::abs(dir[i]) < 1e-6f) {
                if (a[i] < minB[i] || a[i] > maxB[i])
                    return false;
            } else {
                float invD = 1.0f / dir[i];
                float t1 = (minB[i] - a[i]) * invD;
                float t2 = (maxB[i] - a[i]) * invD;
                if (t1 > t2) std::swap(t1, t2);
                tmin = std::max(tmin, t1);
                tmax = std::min(tmax, t2);
                if (tmin > tmax)
                    return false;
            }
        }
        return (tmax >= 0.0f && tmin <= 1.0f);
    };

    // 判断函数图像（顶点+边）是否与指定超立方体相交
    auto intersectsHypercube = [&](const glm::vec4& center) -> bool {
        // 顶点检测
        for (const auto& pos : mFunctionPos) {
            if (pointInHypercube(pos, center))
                return true;
        }

        // 边检测
        if (hasGridEdges) {
            // 水平边：yi 方向
            for (uint32_t xi = 0; xi < COUNT; ++xi) {
                for (uint32_t yi = 0; yi < COUNT - 1; ++yi) {
                    uint32_t i0 = xi * COUNT + yi;
                    uint32_t i1 = xi * COUNT + yi + 1;
                    if (segmentIntersectsHypercube(mFunctionPos[i0], mFunctionPos[i1], center))
                        return true;
                }
            }
            // 垂直边：xi 方向
            for (uint32_t xi = 0; xi < COUNT - 1; ++xi) {
                for (uint32_t yi = 0; yi < COUNT; ++yi) {
                    uint32_t i0 = xi * COUNT + yi;
                    uint32_t i1 = (xi + 1) * COUNT + yi;
                    if (segmentIntersectsHypercube(mFunctionPos[i0], mFunctionPos[i1], center))
                        return true;
                }
            }
        }
        return false;
    };
    for (const auto& targetCenter : mMarksPos) {
        if (!intersectsHypercube(targetCenter)){
            return 0;
        }
    }
    for (const auto& banCenter : mBanPos) {
        if (intersectsHypercube(banCenter))
            return -1;
    }

    return 1;
}
glm::vec3 hslToRgb(float h, float s, float l) {
    auto hue2rgb = [](float p, float q, float t) -> float {
        if (t < 0.f) t += 1.f;
        if (t > 1.f) t -= 1.f;
        if (t < 1.f/6.f) return p + (q - p) * 6.f * t;
        if (t < 1.f/2.f) return q;
        if (t < 2.f/3.f) return p + (q - p) * (2.f/3.f - t) * 6.f;
        return p;
    };

    if (s == 0.f) {
        return glm::vec3(l, l, l); // 灰色
    }

    float q = (l < 0.5f) ? l * (1.f + s) : l + s - l * s;
    float p = 2.f * l - q;

    float r = hue2rgb(p, q, h + 1.f/3.f);
    float g = hue2rgb(p, q, h);
    float b = hue2rgb(p, q, h - 1.f/3.f);

    return glm::vec3(r, g, b);
}
void Game::Draw(vk::CommandBuffer command, vk::PipelineLayout layout){
    uint32_t dynamicOffset = 0;
    mTesseract.Bind(command);
    for (uint32_t iw = 0; iw < MAP_HYPER; ++iw) {
        for (uint32_t iz = 0; iz < MAP_DEPTH; ++iz) {
            for (uint32_t iy = 0; iy < MAP_HEIGHT; ++iy) {
                for (uint32_t ix = 0; ix < MAP_WIDTH; ++ix) {
                    const uint32_t i = HYPER_DEPTH_ROW_COLUMN_TO_INDEX(iw, iz, iy, ix, MAP_DEPTH, MAP_HEIGHT, MAP_WIDTH);
                    dynamicOffset = i * uniform.marks.GetSize();
                    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 2u, descriptorSet[1], dynamicOffset);
                    if(mMap[ix][iy][iz][iw] == Map_Type::Ban){
                        mTesseract.Draw(command, 16);
                    }
                    else if(mMap[ix][iy][iz][iw] == Map_Type::history){
                        mTesseract.Draw(command, 32);
                    }
                    else if(mMap[ix][iy][iz][iw] == Map_Type::Marks){
                        mTesseract.Draw(command);
                    }
                }
            }
        }
    }
    dynamicOffset = 0;
    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 2u, descriptorSet[0], dynamicOffset);
    mFunction.Bind(command);
    mFunction.Draw(command);
}

void Game::DrawGrid(vk::CommandBuffer command, vk::PipelineLayout layout){
    uint32_t dynamicOffset = 0;
    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 2u, descriptorSet[0], dynamicOffset);
    mGrid.Draw(command, layout);
}

void Game::DrawEdge(vk::CommandBuffer command, vk::PipelineLayout layout){
    uint32_t dynamicOffset = 0;
    command.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, layout, 2u, descriptorSet[2], dynamicOffset);
    mTesseract.DrawEdge(command, layout);
}
uint32_t Game::GetMapTypeCount(Map_Type type)const noexcept{
    uint32_t count = 0;
    const int CELLS_PER_DIM = MAP_WIDTH;
    for (int iw = 0; iw < CELLS_PER_DIM; ++iw) {
        for (int iz = 0; iz < CELLS_PER_DIM; ++iz) {
            for (int iy = 0; iy < CELLS_PER_DIM; ++iy) {
                for (int ix = 0; ix < CELLS_PER_DIM; ++ix) {
                    if(mMap[ix][iy][iz][iw] == type){
                        ++count;
                    }
                }
            }
        }
    }
    return count;
}
bool Game::Next(){
    ++mBanCount;
    ++mMarksCount;
    SetHistroy();
    ClearMapType();
    const uint32_t marksCountt = mMarksCount + mBanCount;
    const uint32_t historyCount = GetMapTypeCount(Map_Type::history);
    const uint32_t totalCount = MAP_WIDTH * MAP_HEIGHT * MAP_DEPTH * MAP_HYPER;
    if(mMode == GameMode::Local){
        return marksCountt + historyCount < totalCount;
    }
    return marksCountt < totalCount;
}
void Game::ResetMap(){
    const int CELLS_PER_DIM = MAP_WIDTH;
    for (int iw = 0; iw < CELLS_PER_DIM; ++iw) {
        for (int iz = 0; iz < CELLS_PER_DIM; ++iz) {
            for (int iy = 0; iy < CELLS_PER_DIM; ++iy) {
                for (int ix = 0; ix < CELLS_PER_DIM; ++ix) {
                    mMap[ix][iy][iz][iw] = Map_Type::Empty;
                }
            }
        }
    }
}
void Game::RandTarget(){
    for (size_t i = 0; i < mMarksCount + mBanCount; i++){
        do{
            uint32_t count = rand() % 10;
            for (size_t i = 0; i < count; i++){
                MoveSelect(2 * (rand() % 2) - 1.0f, 2 * (rand() % 2) - 1.0f, 2 * (rand() % 2) - 1.0f, 2 * (rand() % 2) - 1.0f);
            }
        }while(!SetMap());
    }
}
void Game::Setup(const vulkan::Device &device, vk::Queue graphics, const vulkan::Pool &pool){
    mSelectPos = glm::uvec4(MAP_WIDTH / 2, MAP_HEIGHT / 2, MAP_DEPTH / 2, MAP_HYPER / 2);

    initializeExprtk();

    SetupDescriptorSetLayout(device);

    CreateUniform(device);

    UpdateDescriptorSetLayout(device, pool);

    mGrid.Update(device, graphics, pool);
    mTesseract.Update(device, graphics, pool);
}
std::string Game::SetFunction(const vulkan::Device &device, const std::string&funStr, vk::Queue graphics, const vulkan::Pool &pool){
    mExpression.release();
    if(!mExpression.register_symbol_table(mSymbol_table)){
        spdlog::error("in function {}:failed to register symbol", __FUNCTION__);
    }
    if(!mParser.compile(funStr, mExpression)){
        return mParser.error();
    }

    mFunctionPos.clear();

    float range = 5;
    const float step = STEP(range);
    const float range_min = range * -1.0f;
    const uint32_t COUNT = static_cast<uint32_t>((range - range_min) / step) + 1;
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    vertices.reserve(COUNT * COUNT);
    indices.reserve((COUNT - 1) * (COUNT * 2 + 1)); // strip + restart
    for (uint32_t ux = 0; ux < COUNT; ++ux) {
        float r = range_min + ux * step;//如果xi是float则不需要这么写
        for (uint32_t uy = 0; uy < COUNT; ++uy) {
            float i_coord = range_min + uy * step;
            z = cmplx::complex_t(r, i_coord);
            a = cmplx::complex_t(r, 0);
            ib = cmplx::complex_t(0, i_coord);
            cmplx::complex_t val = mExpression.value();
            
            Vertex v;

            v.pos = glm::vec4(z.c_.real(), z.c_.imag(), val.c_.real(), val.c_.imag());
            mFunctionPos.push_back(v.pos);
            double mag   = std::abs(val.c_);
            double arg   = std::arg(val.c_);

            //域着色：色相=辐角，亮度=对数模长
            float hue = static_cast<float>((arg / (2.0 * M_PI) + 0.5));// 映射到[0,1]
            double logMag = std::log(mag + 1e-12);  // 避免log(0)
            float lightness = 0.55f + 0.35f * std::tanh(static_cast<float>(logMag * 0.7f));

            glm::vec3 color = hslToRgb(hue, 0.9f, lightness);

            // 特殊标记：零点（深蓝）、极点（亮红）
            const float zeroThresh = 1e-2f;
            const float poleThresh = 40.0f;
            if (mag < zeroThresh) {
                color = glm::vec3(0.0f, 0.1f, 1.0f);
            } else if (mag > poleThresh) {
                color = glm::vec3(1.0f, 0.25f, 0.25f);
            }
            v.color = color;
            vertices.push_back(v);
        }
    }
    for (uint32_t xi = 0; xi < COUNT - 1; ++xi) {
        for (uint32_t yi = 0; yi < COUNT - 1; ++yi) {
            uint32_t tl = xi * COUNT + yi;          // top-left
            uint32_t tr = xi * COUNT + yi + 1;      // top-right
            uint32_t bl = (xi + 1) * COUNT + yi;    // bottom-left
            uint32_t br = (xi + 1) * COUNT + yi + 1;// bottom-right

            // 两个三角形，保持一致的缠绕顺序（这里假设逆时针）
            // 三角形1: tl -> tr -> bl
            indices.push_back(tl);
            indices.push_back(tr);
            indices.push_back(bl);
            // 三角形2: tr -> br -> bl
            indices.push_back(tr);
            indices.push_back(br);
            indices.push_back(bl);
        }
    }
    if(!mFunction.IsVaildIndex() || !mFunction.IsVaildVertex() || mFunction.GetIndexCount() < indices.size() || mFunction.GetVertexCount() < vertices.size()){
        mFunction.CreateIndexBuffer(device, indices.data(), sizeof(uint16_t) * indices.size(), graphics, pool);
        mFunction.CreateVertexBuffer(device, vertices.data(), sizeof(Vertex) * vertices.size(), vertices.size(), graphics, pool);
    }
    else{
        mFunction.SetIndexCount(indices.size());
        mFunction.UpdateIndexData(device, indices.data(), graphics, pool);
        mFunction.UpdateVertexData(device, vertices.data(), graphics, pool);
    }
    return "";
}