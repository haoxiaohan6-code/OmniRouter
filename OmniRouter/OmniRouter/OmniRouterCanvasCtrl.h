#pragma once
#include <afxwin.h>
#include <vector>
#include <utility>

using TCanvasPoint = std::pair<double, double>;
using TCanvasRing = std::vector<TCanvasPoint>;

// 画布交互模式枚举
enum class ECanvasMode
{
    None,        // 普通浏览模式（仍支持滚轮缩放与中键平移）
    DrawPolygon, // 屏幕左键逐点添加顶点，右键闭合多边形生成 WKT
    EditVertex,  // 选中当前活动面后，左键拖动顶点实时修改坐标（支持外环及孔洞顶点）
    SetStart,    // 左键点击设置路径规划起点
    SetEnd       // 左键点击设置路径规划终点
};

// 单个图层多边形及其显示样式（rings[0] 为外环，rings[1..] 为孔洞内环）
struct SCanvasPolygon
{
    std::vector<TCanvasRing> rings;
    COLORREF borderColor = RGB(148, 163, 184);
    COLORREF fillColor = RGB(226, 232, 240);
    bool bIsAdded = false;
};

/**
 * @brief 自定义地理坐标画布控件（派生自 CStatic，支持带孔洞多边形）
 */
class COmniRouterCanvasCtrl : public CStatic
{
    DECLARE_DYNAMIC(COmniRouterCanvasCtrl)

public:
    COmniRouterCanvasCtrl() = default;
    virtual ~COmniRouterCanvasCtrl() = default;

    void SetMode(ECanvasMode eMode);
    ECanvasMode GetMode() const { return m_eMode; }

    // 设置背景面（支持单环或带孔洞的多环）
    void SetBoundsRings(const std::vector<TCanvasRing>& rings);
    void SetBoundsRing(const TCanvasRing& ring);

    // 设置图层多边形集合；bFitView 为 true 时才重置地图中心与缩放范围
    void SetStyledPolygons(const std::vector<SCanvasPolygon>& polys, bool bFitView = false);
    bool SetLastAddedPolygonColors(COLORREF borderColor, COLORREF fillColor);

    // 设置当前编辑/高亮多边形（rings[0] 为外环，rings[1..] 为孔洞；SetActiveRing 兼容单环输入）
    void SetActiveRings(const std::vector<TCanvasRing>& rings);
    void SetActiveRing(const TCanvasRing& ring);

    void ClearDraftPoints();
    void FitToData();

    // 路径规划起终点与航迹显示
    void SetStartPoint(double lon, double lat);
    void SetEndPoint(double lon, double lat);
    void SetRoutePath(const std::vector<TCanvasPoint>& routePts);
    void ClearRoutePath();
    void ClearRouteAndPoints();
    bool HasStartPoint() const { return m_bHasStart; }
    bool HasEndPoint() const { return m_bHasEnd; }
    TCanvasPoint GetStartPoint() const { return m_ptStart; }
    TCanvasPoint GetEndPoint() const { return m_ptEnd; }

    static constexpr UINT WM_CANVAS_WKT_CHANGED = WM_APP + 101;
    static constexpr UINT WM_CANVAS_POLYGON_FINISHED = WM_APP + 102;
    static constexpr UINT WM_CANVAS_START_SET = WM_APP + 103;
    static constexpr UINT WM_CANVAS_END_SET = WM_APP + 104;

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMButtonUp(UINT nFlags, CPoint point);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    DECLARE_MESSAGE_MAP()

private:
    ECanvasMode m_eMode = ECanvasMode::None;

    std::vector<TCanvasRing> m_boundsRings;
    std::vector<SCanvasPolygon> m_refPolys;
    std::vector<TCanvasRing> m_activeRings;
    TCanvasRing m_draftPts;

    bool m_bHasStart = false;
    TCanvasPoint m_ptStart{};
    bool m_bHasEnd = false;
    TCanvasPoint m_ptEnd{};
    std::vector<TCanvasPoint> m_routePts;

    double m_dMinX = 0.0, m_dMaxX = 1.0, m_dMinY = 0.0, m_dMaxY = 1.0;
    double m_dScale = 1.0;
    double m_dOffsetX = 0.0;
    double m_dOffsetY = 0.0;

    int m_nDragRingIdx = -1;
    int m_nDragPtIdx = -1;
    bool m_bPanning = false;
    CPoint m_ptLastPan{};

    static void NormalizeOpenRing(TCanvasRing& ring);
    static void AppendClosedRingToWkt(CString& strWkt, const TCanvasRing& ring);

    CPoint MapToScreen(double x, double y) const;
    TCanvasPoint ScreenToMap(CPoint pt) const;
    bool HitTestActiveVertex(CPoint pt, int& outRingIdx, int& outPtIdx, double dMaxPixelDist = 8.0) const;
    CString BuildClosedWkt(const TCanvasRing& outerRing) const;
    CString BuildMultiRingWkt(const std::vector<TCanvasRing>& rings) const;

    void DrawMultiRingPolygon(
        CDC& dc,
        const std::vector<TCanvasRing>& rings,
        int penStyle,
        int penWidth,
        COLORREF borderColor,
        COLORREF fillColor,
        bool bDrawHandles,
        COLORREF handleColor) const;

    void DrawDraftPolyline(CDC& dc, const TCanvasRing& pts) const;
    void DrawRouteAndMarkers(CDC& dc) const;
};