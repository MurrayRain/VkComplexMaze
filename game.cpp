#include "game.h"
#include "transform.hpp"
#include <iostream>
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
glm::vec3 Game::CalcColor(const std::complex<double>&z, const std::complex<double>&val){
    auto eval_at = [&](double re, double im) {
        // 保存当前状态，防止破坏主循环
        auto saved_z  = this->z;
        auto saved_a  = this->a;
        auto saved_ib = this->ib;
        auto saved_b  = this->b;

        // 按你的主循环方式设置变量
        this->z  = cmplx::complex_t(re, im);
        this->a  = cmplx::complex_t(re, 0.0);
        this->ib = cmplx::complex_t(0.0, im);
        this->b  = cmplx::complex_t(im, 0.0);

        cmplx::complex_t result = mExpression.value();

        // 恢复原来的值，避免影响后面代码
        this->z  = saved_z;
        this->a  = saved_a;
        this->ib = saved_ib;
        this->b  = saved_b;

        return result;
    };
    const float step = STEP(mRange);
    const double h = step * 1e-4;
    double mag   = std::abs(val);
    double arg   = std::arg(val);

    //域着色:色相=辐角，亮度=对数模长
    float hue = static_cast<float>((arg / (2.0 * M_PI) + 0.5));// 映射到[0,1]
    double logMag = std::log(mag + 1e-12);//避免log(0)
    float lightness = 0.55f + 0.35f * std::tanh(static_cast<float>(logMag * 0.7f));

    glm::vec3 color = hslToRgb(hue, 0.9f, lightness);

    //特殊标记:零点(深蓝)、极点(亮红)
    const float zeroThresh = 1e-2f;
    const float poleThresh = 40.0f;
    const float derivThresh = 1000.0f;     // 导数模的阈值，根据函数调整
    // const float poleDerivThresh = 1000.0f;

    cmplx::complex_t f_plus_x  = eval_at(z.real() + h, z.imag());
    cmplx::complex_t f_minus_x = eval_at(z.real() - h, z.imag());
    cmplx::complex_t f_plus_y  = eval_at(z.real(), z.imag() + h);
    cmplx::complex_t f_minus_y = eval_at(z.real(), z.imag() - h);

    cmplx::complex_t dfdx = (f_plus_x - f_minus_x) / (2.0 * h);
    cmplx::complex_t dfdy = (f_plus_y - f_minus_y) / (2.0 * h);

    double abs_df  = std::abs(dfdx.c_);
    // 柯西-黎曼条件：df/dx + i * df/dy = 0(对解析函数成立)// 检测非解析点的粗略近似
    cmplx::complex_t cr_check = dfdx - cmplx::complex_t(0.0, -1.0) * dfdy;
    double diff_cr = std::abs(cr_check.c_);
    double norm_df = abs_df + std::abs(dfdy.c_);

    // 零点：|f| 很小
    if (mag < zeroThresh) {
        color = glm::vec3(0.0f, 0.1f, 1.0f);
    }
    // 极点：|f| 或 |df/dx| 极大（比原来多了一个导数条件，减少误判）
    else if (mag > poleThresh || abs_df > derivThresh) {
        color = glm::vec3(1.0f, 0, 0);
    }
    // 非解析点（枝点、本性奇点等）：柯西-黎曼明显不成立
    else if (diff_cr > 1e-3 * norm_df && norm_df > 1e-12) {
        color = glm::vec3(0.9f, 0.1f, 0.9f);        // 洋红色
    }
    return color;

    // double mag = std::abs(val);
    // double arg = std::arg(val);

    // const float zeroThresh = 1e-2f;
    // const float poleThresh = 40.0f;
    // const float derivThresh = 1000.0f;     // 导数模的阈值，根据函数调整
    // const float poleDerivThresh = 1000.0f;

    // // 域着色：色相 = 辐角，亮度 = 对数模长
    // float hue = static_cast<float>((arg / (2.0 * M_PI) + 0.5));  // 映射到[0,1]
    // double logMag = std::log(mag + 1e-12);                        // 避免log(0)
    // float lightness = 0.55f + 0.35f * std::tanh(static_cast<float>(logMag * 0.7f));
    // if (mag < zeroThresh) {
    //     return glm::vec3(0.0f, 0.1f, 1.0f);
    // }
    // // 极点：|f| 或 |df/dx| 极大（比原来多了一个导数条件，减少误判）
    // else if (mag > poleThresh) {
    //     return glm::vec3(1.0f, 0.25f, 0.25f);
    // }
    // return hslToRgb(hue, 0.9f, lightness);
}

std::vector<glm::vec4> Game::GetFunctionPos(const std::string &function){
    mExpression.release();
    if(!mExpression.register_symbol_table(mSymbol_table)){
        spdlog::error("in function {}:failed to register symbol", __FUNCTION__);
        return {};
    }
    if(!mParser.compile(function, mExpression)){
        return {};
    }
    std::vector<glm::vec4>functionPos;

    const float step = STEP(mRange);
    const float range_min = mRange * -1.0f;
    const uint32_t COUNT = static_cast<uint32_t>((mRange - range_min) / step) + 1;
    for (uint32_t ux = 0; ux < COUNT; ++ux) {
        float r = range_min + ux * step;//如果xi是float则不需要这么写
        for (uint32_t uy = 0; uy < COUNT; ++uy) {
            float i = range_min + uy * step;
            z = cmplx::complex_t(r, i);
            a = cmplx::complex_t(r, 0);
            ib = cmplx::complex_t(0, i);
            b = cmplx::complex_t(i, 0);
            cmplx::complex_t val = mExpression.value();
            functionPos.push_back(glm::vec4(z.c_.real(), z.c_.imag(), val.c_.real(), val.c_.imag()));
        }
    }
    return functionPos;
}
void Game::InitializeExprtk(){
    mSymbol_table.add_variable("z", z);
    mSymbol_table.add_variable("x", a);
    mSymbol_table.add_variable("y", b);
    mSymbol_table.add_variable("yi", ib);
    mSymbol_table.add_variable("iy", ib);
    mSymbol_table.add_variable("a", a);
    mSymbol_table.add_variable("b", b);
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
                        if(mMode == GameMode::Local)
                            mMap[ix][iy][iz][iw] = Map_Type::history;
                        else
                            mMap[ix][iy][iz][iw] = Map_Type::Empty;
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
    mFunction.indexCount = 0;
    mFunction.vertexCount = 0;
}
void Game::Cleanup(vk::Device device, vma::Allocator allocator){
    mGrid.Cleanup(device, allocator);
    mFunction.destroy(allocator);
    mTesseract.Cleanup(device, allocator);
}
auto pointInHypercube(const glm::vec4& p, const glm::vec4& c) {
    const float halfSize = 0.5f;// 超立方体半边长
    return glm::all(glm::lessThanEqual(glm::abs(p - c), glm::vec4(halfSize)));
};
bool segmentIntersectsHypercube(const glm::vec4& arrowTail, const glm::vec4& arrowHead, const glm::vec4& gemCore){
    const float halfSize = 0.5f;// 超立方体半边长
    if (pointInHypercube(arrowTail, gemCore) || pointInHypercube(arrowHead, gemCore))
        return true;

    const glm::vec4 flyDir    = arrowHead - arrowTail;
    const glm::vec4 lowerWall = gemCore - glm::vec4(halfSize);
    const glm::vec4 upperWall = gemCore + glm::vec4(halfSize);

    float tEnter = 0.0f, tExit = 1.0f;

    for (int i = 0; i < 4; ++i)
    {
        if (std::abs(flyDir[i]) < 1e-6f)
        {
            if (arrowTail[i] < lowerWall[i] || arrowTail[i] > upperWall[i])
                return false;
        }
        else
        {
            float invV    = 1.0f / flyDir[i];
            float hitNear = (lowerWall[i] - arrowTail[i]) * invV;
            float hitFar  = (upperWall[i] - arrowTail[i]) * invV;
            if (hitNear > hitFar) std::swap(hitNear, hitFar);
            tEnter = std::max(tEnter, hitNear);
            tExit  = std::min(tExit, hitFar);
            if (tEnter > tExit)
                return false;
        }
    }

    return (tExit >= 0.0f && tEnter <= 1.0f);
}
bool intersectsHypercube(const glm::vec4& center, const std::vector<glm::vec4>&functionPos){
    // 顶点检测
    uint32_t COUNT = static_cast<uint32_t>(std::sqrt(functionPos.size()));
    bool hasGridEdges = (COUNT > 1 && COUNT * COUNT == functionPos.size());
    for (const auto& pos : functionPos) {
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
                if (segmentIntersectsHypercube(functionPos[i0], functionPos[i1], center))
                    return true;
            }
        }

        // 垂直边：xi 方向
        for (uint32_t xi = 0; xi < COUNT - 1; ++xi) {
            for (uint32_t yi = 0; yi < COUNT; ++yi) {
                uint32_t i0 = xi * COUNT + yi;
                uint32_t i1 = (xi + 1) * COUNT + yi;
                if (segmentIntersectsHypercube(functionPos[i0], functionPos[i1], center))
                    return true;
            }
        }
    }

    return false;
}
int32_t Game::Done(){
    if (mFunctionPos.empty() || mMarksPos.empty())
        return false;
    for (const auto& targetCenter : mMarksPos) {
        if (!intersectsHypercube(targetCenter, mFunctionPos)){
            return 0;
        }
    }
    for (const auto& banCenter : mBanPos) {
        if (intersectsHypercube(banCenter, mFunctionPos))
            return -1;
    }

    return 1;
}
void Game::DrawMarks(vk::CommandBuffer command, vk::PipelineLayout layout, const mglm::mat5&rotate){
    mTesseract.Bind(command);
    const float GRID_TOTAL_SIZE = 10.0f;
    const float cubeSize = GRID_TOTAL_SIZE / MAP_WIDTH;
    const float offset = (MAP_WIDTH - 1) / 2.0f * cubeSize;
    PushConstant pc;
    const mglm::mat5 scale = mglm::scale(mglm::mat5(1.0f), mglm::vec4(cubeSize));
    for (uint32_t iw = 0; iw < MAP_HYPER; ++iw) {
        for (uint32_t iz = 0; iz < MAP_DEPTH; ++iz) {
            for (uint32_t iy = 0; iy < MAP_HEIGHT; ++iy) {
                for (uint32_t ix = 0; ix < MAP_WIDTH; ++ix) {
                    if(mMap[ix][iy][iz][iw] != Map_Type::Empty){
                        const mglm::vec4 pos = mglm::vec4(ix - offset, iy - offset, iz - offset, iw - offset);
                        pc.model = mglm::translate(mglm::mat5(1.0f) , pos) * rotate * scale;
                        command.pushConstants(layout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant), &pc);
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
    }
}

void Game::DrawGrid(vk::CommandBuffer command){
    mGrid.Draw(command);
}

void Game::DrawEdge(vk::CommandBuffer command, vk::PipelineLayout layout, const mglm::mat5&rotate){
    const float GRID_TOTAL_SIZE = 10.0f;
    const float cubeSize = GRID_TOTAL_SIZE / MAP_WIDTH;
    const float offset = (MAP_WIDTH - 1) / 2.0f * cubeSize;
    PushConstant pc;
    const mglm::mat5 scale = mglm::scale(mglm::mat5(1.0f), mglm::vec4(cubeSize)), translation = mglm::translate(mglm::mat5(1.0f) , mglm::vec4(mSelectPos.x - offset, mSelectPos.y - offset, mSelectPos.z - offset, mSelectPos.w - offset));
    pc.model = translation * rotate * scale;
    command.pushConstants(layout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(PushConstant), &pc);
    mTesseract.DrawEdge(command);
}
void Game::DrawFunction(vk::CommandBuffer command){
    mFunction.bind(command).draw(command);
}
uint32_t Game::GetMapTypeCount(Map_Type type) const noexcept{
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
    memset(mMap, 0, sizeof(mMap));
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
void Game::Setup(const vkb::Device&device, vma::Allocator allocator, vk::Queue graphics, const vulkan::Pool &pool){
    mSelectPos = glm::uvec4(MAP_WIDTH / 2, MAP_HEIGHT / 2, MAP_DEPTH / 2, MAP_HYPER / 2);

    InitializeExprtk();

    mGrid.Update(device.device, allocator, graphics, pool.command);
    mTesseract.Update(device.device, allocator, graphics, pool.command);
}

std::string Game::SetFunction(vk::Device device, vma::Allocator allocator, const std::string&function, vk::Queue graphics, vk::CommandPool pool){
    // mExpression.release();
    // if(!mExpression.register_symbol_table(mSymbol_table)){
    //     spdlog::error("in function {}:failed to register symbol", __FUNCTION__);
    //     return "failed to register symbol";
    // }
    if(!mParser.compile(function, mExpression)){
        return mParser.error();
    }

    mFunctionPos.clear();

    const float step = STEP(mRange);
    const float range_min = mRange * -1.0f;
    const uint32_t COUNT = static_cast<uint32_t>((mRange - range_min) / step) + 1;
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    vertices.reserve(COUNT * COUNT);
    indices.reserve((COUNT - 1) * (COUNT * 2 + 1)); // strip + restart
    for (uint32_t ux = 0; ux < COUNT; ++ux) {
        float r = range_min + ux * step;//如果xi是float则不需要这么写
        for (uint32_t uy = 0; uy < COUNT; ++uy) {
            float i = range_min + uy * step;
            z = cmplx::complex_t(r, i);
            a = cmplx::complex_t(r, 0);
            ib = cmplx::complex_t(0, i);
            b = cmplx::complex_t(i, 0);
            cmplx::complex_t val = mExpression.value();
            
            Vertex v;

            v.pos = glm::vec4(z.c_.real(), z.c_.imag(), val.c_.real(), val.c_.imag());
            mFunctionPos.push_back(v.pos);

            v.color = CalcColor(z, val);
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
    if(mFunction.index.buffer == VK_NULL_HANDLE || mFunction.vertex.buffer == VK_NULL_HANDLE || mFunction.indexCount < indices.size() || mFunction.vertexCount < vertices.size()){
        vulkan::MeshBuilder builder(allocator, sizeof(uint16_t) * indices.size(), sizeof(Vertex) * vertices.size());

        mFunction.destroy(allocator);
        mFunction = builder.add_transfer_usage_flags().build();
    }
    else{
        mFunction.indexCount = indices.size();
    }
    mFunction.index.update(device, allocator, indices.data(), graphics, pool);
    mFunction.vertex.update(device, allocator, vertices.data(), graphics, pool);
    return "";
}