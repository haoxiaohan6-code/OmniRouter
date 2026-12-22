// ============================================================================
//  OmniRouterCoreApi.h
//  OmniRouter 核心库（OmniRouterCore.dll）唯一对外头文件。
//
//  本文件只描述引擎对外提供的能力：
//    背景面构建、障碍物面生成与管理、路径规划。
//  实现细节全部封装在库内部，调用方只需包含本文件即可使用全部功能。

//
//  典型用法：
//      #include "OmniRouterCoreApi.h"
//      omnirouter::COmniRouterEngine engine;
//      std::wstring err;
//      if (!engine.Initialize(&err)) { /* 显示 err */ }
//      std::vector<omnirouter::StyledPolygon> polys;
//      engine.GetStyledPolygons(polys);   // 拿绘制数据，界面自己画
//      engine.Shutdown(true);             // 退出时释放并 REPACK
// ============================================================================

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#ifdef OMNIROUTERCORE_EXPORTS
#    define OMNIROUTER_API __declspec(dllexport)
#else
#    define OMNIROUTER_API __declspec(dllimport)
#endif

namespace omnirouter
{

    // ---------------------------------------------------------------------------
    // 枚举：与原工程 OmniRouterDlg.h 中的枚举取值完全一致，便于配置 ini 兼容
    // ---------------------------------------------------------------------------

    // 背景面形状
    enum class BackgroundShape : std::int32_t
    {
        Rectangle = 0,        // 矩形（默认）
        Ellipse = 1,          // 椭圆形
        IrregularPolygon = 2  // 不规则多边形
    };

    // 障碍物形状（同一类型颜色固定）
    enum class ObstacleKind : std::int32_t
    {
        Rect = 0,
        Circle = 1,
        Ellipse = 2,
        Irregular = 3
    };

    // 障碍物生成模式
    enum class ObstacleMode : std::int32_t
    {
        UniformRect = 0,     // 间隔均匀的矩形障碍物
        UniformCircle = 1,   // 间隔均匀的圆形障碍物
        UniformEllipse = 2,  // 间隔均匀的椭圆形障碍物
        RandomMixed = 3,     // 随机混合（矩形、圆形、椭圆形、不规则多边形）
        RandomPolygon = 4    // 完全随机多边形障碍物
    };

    // 路径规划结果状态
    enum class RouteStatus : std::int32_t
    {
        Success = 0,         // 规划成功
        TopologyFailed = 1,  // 拓扑模型构建/加载失败
        InvalidStart = 2,    // 起点不在可行区域内
        InvalidEnd = 3,      // 终点不在可行区域内
        NoPath = 4           // 未找到有效路径
    };

    // ---------------------------------------------------------------------------
    // 数据结构（纯 POD / 标准库容器，无第三方类型）
    // ---------------------------------------------------------------------------

    // 地理坐标点（经纬度，单位：度）
    struct GeoPoint
    {
        double lon = 0.0;
        double lat = 0.0;
    };

    // 一个环（外环或孔洞）；点序为闭合顺序，首尾点可能重复
    struct GeoRing
    {
        std::vector<GeoPoint> points;
    };

    // 带显示样式的多边形：rings[0] 为外环，rings[1..] 为孔洞
    struct StyledPolygon
    {
        std::vector<GeoRing> rings;
        std::uint32_t borderColor = 0u;  // COLORREF，调用方按 COLORREF 解释
        std::uint32_t fillColor = 0u;    // COLORREF
        bool added = false;              // 是否为编辑产生的要素
    };

    // 要素列表项
    struct FeatureInfo
    {
        std::int64_t fid = -1;
        std::wstring name;
        double area = 0.0;
    };

    // 路径规划结果
    struct RouteResult
    {
        RouteStatus status = RouteStatus::NoPath;
        std::vector<GeoPoint> path;      // 规划出的航迹点
        bool topologyRebuilt = false;    // 本次是否重建了网格拓扑模型
        std::wstring message;            // 供界面直接显示的状态文案
    };

    // ---------------------------------------------------------------------------
    // 核心引擎类：背景面 / 障碍物面 / 图层读写 / 剩余可行面 / 路径规划
    //   线程模型：非线程安全，须在单一线程内顺序调用。
    //   生命周期：先 Initialize()，用完 Shutdown()。
    // ---------------------------------------------------------------------------

    class OMNIROUTER_API COmniRouterEngine
    {
    public:
        COmniRouterEngine();
        ~COmniRouterEngine();

        COmniRouterEngine(const COmniRouterEngine&) = delete;
        COmniRouterEngine& operator=(const COmniRouterEngine&) = delete;
        COmniRouterEngine(COmniRouterEngine&&) = delete;
        COmniRouterEngine& operator=(COmniRouterEngine&&) = delete;

        // -------- 生命周期 -----------------------------------------------------
        // 初始化：注册数据格式驱动、准备工作区目录、读取并写入配置 ini、
        //         打开（或创建）障碍物面图层文件、必要时生成默认障碍物面并输出可行面图层。
        // 返回 false 时 errorMessage 带回原因（可为 nullptr）。
        bool Initialize(std::wstring* errorMessage = nullptr);

        // 释放：repackShapefile 为 true 时对图层执行 REPACK 压缩。
        void Shutdown(bool repackShapefile = false);

        bool IsInitialized() const;

        // -------- 背景面 -------------------------------------------------------
        BackgroundShape GetBackgroundShape() const;

        // 是否启用"越界要素过滤"（对应 ini 中 EnableBoundsFilter）
        bool IsBoundsFilterEnabled() const;

        // 背景面环集合（rings[0] 外环，其余为孔洞）；失败返回 false
        bool GetBackgroundRings(std::vector<GeoRing>& rings) const;

        // 背景面 WKT（原始字符串）
        std::wstring GetBackgroundWkt() const;

        // 以当前背景面中心为基准，按"范围公里数"重新生成背景面（保持当前形状）
        void ApplyBackgroundRangeKm(double rangeKm);

        // -------- 障碍物面 -----------------------------------------------------
        ObstacleMode GetObstacleMode() const;
        void SetObstacleMode(ObstacleMode mode);

        // 按模式重建障碍物面（内部会清空原障碍物、写 SHP、输出剩余面）。
        // rangeKm > 0 时先把背景面按该公里数重置；shape 为新的背景面形状。
        // 返回实际生成的障碍物个数（满额 16）。
        int RegenerateObstacles(ObstacleMode mode, BackgroundShape shape, double rangeKm,
            bool clearExisting = true);

        // 用 WKT 新增一个障碍物面（越界自动丢弃）。成功返回新要素 FID，失败返回 -1。
        std::int64_t AddObstacleFromWkt(const std::wstring& wkt, const std::wstring& name);

        // 用 WKT 修改指定 FID 的障碍物面；越界则删除该要素并重建默认面。
        // 成功返回 true。
        bool UpdateObstacleFromWkt(std::int64_t fid, const std::wstring& name,
            const std::wstring& wkt);

        bool DeleteObstacle(std::int64_t fid);

        // 要素列表（已按背景面过滤越界要素与面积）
        bool GetFeatures(std::vector<FeatureInfo>& features) const;

        // 指定 FID 的环集合（用于"拖顶点"时载入活动面）
        bool GetFeatureRings(std::int64_t fid, std::vector<GeoRing>& rings) const;

        // 全部障碍物面的绘制数据（含边框色/填充色）
        bool GetStyledPolygons(std::vector<StyledPolygon>& polygons) const;

        // 输出"背景面挖去障碍物"的剩余可行面 SHP；outputPath 为空时写到默认位置
        bool GenerateRemainingAreaShapefile(const std::wstring& outputPath = std::wstring());

        // -------- 路径规划 -----------------------------------------------------
        // 障碍物/背景面变更后拓扑标记为脏，下次 PlanRoute 会自动重建
        bool IsTopologyDirty() const;

        // 规划起点到终点：内部按需重建网格拓扑模型后求解。
        RouteResult PlanRoute(const GeoPoint& start, const GeoPoint& end);

        // -------- 工作区路径 ---------------------------------------------------
        std::wstring GetWorkspaceRoot() const;       // <Exe目录>下的 RouteWorkspace 目录（末尾带分隔符）
        std::wstring GetConfigIniPath() const;       // Obstacles 子目录下的 OmniRouterConfig.ini
        std::wstring GetShapefilePath() const;       // Obstacles 子目录下的 AutoFaces.shp
        std::wstring GetRemainingAreaPath() const;   // RouteInput 子目录下的 RemainingArea.shp

        // -------- 最近一次状态 -------------------------------------------------
        const std::wstring& GetLastError() const;  // 失败原因
        const std::wstring& GetLastHint() const;   // 供状态栏显示的提示文案

    private:
        struct Impl;
        Impl* m_impl = nullptr;
    };

    // 版本标识，便于现场确认 DLL 是否为本次拆分构建
    OMNIROUTER_API const wchar_t* GetOmniRouterCoreVersion();

}  // namespace omnirouter
