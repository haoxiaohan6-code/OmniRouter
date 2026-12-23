#include "pch.h"
#include "OmniRouterCanvasCtrl.h"
#include <algorithm>
#include <cmath>

IMPLEMENT_DYNAMIC(COmniRouterCanvasCtrl, CStatic)

BEGIN_MESSAGE_MAP(COmniRouterCanvasCtrl, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONUP()
    ON_WM_RBUTTONDOWN()
    ON_WM_MBUTTONDOWN()
    ON_WM_MBUTTONUP()
    ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

BOOL COmniRouterCanvasCtrl::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void COmniRouterCanvasCtrl::NormalizeOpenRing(TCanvasRing& ring)
{
    if (ring.size() > 1 &&
        std::fabs(ring.front().first - ring.back().first) < 1e-12 &&
        std::fabs(ring.front().second - ring.back().second) < 1e-12)
    {
        ring.pop_back();
    }
}

void COmniRouterCanvasCtrl::AppendClosedRingToWkt(CString& strWkt, const TCanvasRing& ring)
{
    strWkt += _T("(");
    for (size_t i = 0; i < ring.size(); ++i)
    {
        CString seg;
        seg.Format(_T("%.9f %.9f, "), ring[i].first, ring[i].second);
        strWkt += seg;
    }
    CString closeSeg;
    closeSeg.Format(_T("%.9f %.9f)"), ring.front().first, ring.front().second);
    strWkt += closeSeg;
}

void COmniRouterCanvasCtrl::SetMode(ECanvasMode eMode)
{
    m_eMode = eMode;
    m_nDragRingIdx = -1;
    m_nDragPtIdx = -1;
    if (GetCapture() == this)
    {
        ReleaseCapture();
    }
    if (eMode != ECanvasMode::DrawPolygon)
    {
        m_draftPts.clear();
    }
    Invalidate();
}

void COmniRouterCanvasCtrl::SetBoundsRings(const std::vector<TCanvasRing>& rings)
{
    m_boundsRings.clear();
    for (const auto& r : rings)
    {
        TCanvasRing copy = r;
        NormalizeOpenRing(copy);
        if (copy.size() >= 3)
        {
            m_boundsRings.push_back(std::move(copy));
        }
    }
    Invalidate();
}

void COmniRouterCanvasCtrl::SetBoundsRing(const TCanvasRing& ring)
{
    if (ring.empty())
    {
        SetBoundsRings({});
    }
    else
    {
        SetBoundsRings({ ring });
    }
}

void COmniRouterCanvasCtrl::SetStyledPolygons(const std::vector<SCanvasPolygon>& polys, bool bFitView)
{
    m_refPolys.clear();
    m_refPolys.reserve(polys.size());

    for (const auto& poly : polys)
    {
        SCanvasPolygon normPoly = poly;
        std::vector<TCanvasRing> validRings;
        validRings.reserve(normPoly.rings.size());
        for (auto& r : normPoly.rings)
        {
            NormalizeOpenRing(r);
            if (r.size() >= 3)
            {
                validRings.push_back(std::move(r));
            }
        }
        if (!validRings.empty())
        {
            normPoly.rings = std::move(validRings);
            m_refPolys.push_back(std::move(normPoly));
        }
    }

    if (bFitView)
    {
        FitToData();
    }
    else
    {
        Invalidate();
    }
}

bool COmniRouterCanvasCtrl::SetLastAddedPolygonColors(COLORREF borderColor, COLORREF fillColor)
{
    for (auto it = m_refPolys.rbegin(); it != m_refPolys.rend(); ++it)
    {
        if (it->bIsAdded)
        {
            it->borderColor = borderColor;
            it->fillColor = fillColor;
            Invalidate();
            return true;
        }
    }
    if (!m_refPolys.empty())
    {
        m_refPolys.back().borderColor = borderColor;
        m_refPolys.back().fillColor = fillColor;
        m_refPolys.back().bIsAdded = true;
        Invalidate();
        return true;
    }
    return false;
}

void COmniRouterCanvasCtrl::SetActiveRings(const std::vector<TCanvasRing>& rings)
{
    m_activeRings.clear();
    m_nDragRingIdx = -1;
    m_nDragPtIdx = -1;

    for (const auto& r : rings)
    {
        TCanvasRing copy = r;
        NormalizeOpenRing(copy);
        if (!copy.empty())
        {
            m_activeRings.push_back(std::move(copy));
        }
    }
    Invalidate();
}

void COmniRouterCanvasCtrl::SetActiveRing(const TCanvasRing& ring)
{
    if (ring.empty())
    {
        SetActiveRings({});
    }
    else
    {
        SetActiveRings({ ring });
    }
}

void COmniRouterCanvasCtrl::ClearDraftPoints()
{
    m_draftPts.clear();
    Invalidate();
}

void COmniRouterCanvasCtrl::FitToData()
{
    bool bHasPt = false;
    double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;

    auto expand = [&](double x, double y) {
        minX = ((std::min))(minX, x);
        maxX = ((std::max))(maxX, x);
        minY = ((std::min))(minY, y);
        maxY = ((std::max))(maxY, y);
        bHasPt = true;
        };

    auto expandRings = [&](const std::vector<TCanvasRing>& rings) {
        for (const auto& ring : rings)
        {
            for (const auto& pt : ring)
            {
                expand(pt.first, pt.second);
            }
        }
        };

    expandRings(m_boundsRings);
    for (const auto& poly : m_refPolys)
    {
        expandRings(poly.rings);
    }
    expandRings(m_activeRings);

    if (!bHasPt)
    {
        m_dMinX = 116.25;
        m_dMaxX = 116.45;
        m_dMinY = 39.85;
        m_dMaxY = 40.00;
    }
    else
    {
        const double dx = ((maxX - minX) < 1e-9) ? 0.01 : (maxX - minX);
        const double dy = ((maxY - minY) < 1e-9) ? 0.01 : (maxY - minY);
        m_dMinX = minX - dx * 0.1;
        m_dMaxX = maxX + dx * 0.1;
        m_dMinY = minY - dy * 0.1;
        m_dMaxY = maxY + dy * 0.1;
    }

    CRect rc;
    GetClientRect(&rc);
    const int w = ((std::max))(1, rc.Width() - 40);
    const int h = ((std::max))(1, rc.Height() - 40);

    const double sx = static_cast<double>(w) / ((std::max))(1e-9, m_dMaxX - m_dMinX);
    const double sy = static_cast<double>(h) / ((std::max))(1e-9, m_dMaxY - m_dMinY);
    m_dScale = ((std::min))(sx, sy);
    m_dOffsetX = 0.0;
    m_dOffsetY = 0.0;
    Invalidate();
}

CPoint COmniRouterCanvasCtrl::MapToScreen(double x, double y) const
{
    CRect rc;
    GetClientRect(&rc);
    constexpr double pad = 20.0;
    const int px = static_cast<int>(std::lround(pad + (x - m_dMinX) * m_dScale + m_dOffsetX));
    const int py = static_cast<int>(std::lround(rc.Height() - pad - (y - m_dMinY) * m_dScale + m_dOffsetY));
    return CPoint(px, py);
}

TCanvasPoint COmniRouterCanvasCtrl::ScreenToMap(CPoint pt) const
{
    CRect rc;
    GetClientRect(&rc);
    constexpr double pad = 20.0;
    const double safeScale = (std::fabs(m_dScale) > 1e-15) ? m_dScale : 1.0;
    const double x = m_dMinX + (static_cast<double>(pt.x) - pad - m_dOffsetX) / safeScale;
    const double y = m_dMinY + (static_cast<double>(rc.Height() - pad - pt.y) + m_dOffsetY) / safeScale;
    return { x, y };
}

bool COmniRouterCanvasCtrl::HitTestActiveVertex(CPoint pt, int& outRingIdx, int& outPtIdx, double dMaxPixelDist) const
{
    int bestRing = -1;
    int bestPt = -1;
    double bestDist = dMaxPixelDist;

    for (size_t r = 0; r < m_activeRings.size(); ++r)
    {
        const auto& ring = m_activeRings[r];
        for (size_t i = 0; i < ring.size(); ++i)
        {
            const CPoint sp = MapToScreen(ring[i].first, ring[i].second);
            const double dist = std::hypot(static_cast<double>(sp.x - pt.x), static_cast<double>(sp.y - pt.y));
            if (dist <= bestDist)
            {
                bestDist = dist;
                bestRing = static_cast<int>(r);
                bestPt = static_cast<int>(i);
            }
        }
    }

    if (bestRing >= 0 && bestPt >= 0)
    {
        outRingIdx = bestRing;
        outPtIdx = bestPt;
        return true;
    }
    return false;
}

CString COmniRouterCanvasCtrl::BuildClosedWkt(const TCanvasRing& outerRing) const
{
    if (outerRing.size() < 3) return _T("");
    CString strWkt = _T("POLYGON(");
    AppendClosedRingToWkt(strWkt, outerRing);
    strWkt += _T(")");
    return strWkt;
}

CString COmniRouterCanvasCtrl::BuildMultiRingWkt(const std::vector<TCanvasRing>& rings) const
{
    if (rings.empty() || rings.front().size() < 3) return _T("");

    CString strWkt = _T("POLYGON(");
    bool bAnyRing = false;

    for (size_t r = 0; r < rings.size(); ++r)
    {
        if (rings[r].size() < 3)
        {
            if (r == 0) return _T("");
            continue;
        }
        if (bAnyRing)
        {
            strWkt += _T(", ");
        }
        AppendClosedRingToWkt(strWkt, rings[r]);
        bAnyRing = true;
    }

    if (!bAnyRing) return _T("");
    strWkt += _T(")");
    return strWkt;
}

void COmniRouterCanvasCtrl::DrawMultiRingPolygon(
    CDC& dc,
    const std::vector<TCanvasRing>& rings,
    int penStyle,
    int penWidth,
    COLORREF borderColor,
    COLORREF fillColor,
    bool bDrawHandles,
    COLORREF handleColor) const
{
    if (rings.empty()) return;

    std::vector<std::vector<CPoint>> screenRings;
    screenRings.reserve(rings.size());
    int totalPts = 0;
    std::vector<int> polyCounts;
    polyCounts.reserve(rings.size());

    for (size_t r = 0; r < rings.size(); ++r)
    {
        if (rings[r].size() < 3 && r == 0)
        {
            std::vector<CPoint> linePts;
            linePts.reserve(rings[r].size());
            for (const auto& p : rings[r])
            {
                linePts.push_back(MapToScreen(p.first, p.second));
            }
            CPen pen(penStyle, penWidth, borderColor);
            CPen* pOldPen = dc.SelectObject(&pen);
            if (linePts.size() >= 2)
            {
                dc.MoveTo(linePts[0]);
                for (size_t i = 1; i < linePts.size(); ++i)
                {
                    dc.LineTo(linePts[i]);
                }
            }
            if (bDrawHandles)
            {
                CBrush hBrush(handleColor);
                CBrush* pOldBrush = dc.SelectObject(&hBrush);
                for (const auto& sp : linePts)
                {
                    dc.Ellipse(sp.x - 4, sp.y - 4, sp.x + 4, sp.y + 4);
                }
                dc.SelectObject(pOldBrush);
            }
            dc.SelectObject(pOldPen);
            return;
        }

        if (rings[r].size() >= 3)
        {
            std::vector<CPoint> spRing;
            spRing.reserve(rings[r].size());
            for (const auto& p : rings[r])
            {
                spRing.push_back(MapToScreen(p.first, p.second));
            }
            polyCounts.push_back(static_cast<int>(spRing.size()));
            totalPts += static_cast<int>(spRing.size());
            screenRings.push_back(std::move(spRing));
        }
    }

    if (screenRings.empty() || totalPts <= 0) return;

    std::vector<CPoint> flatPts;
    flatPts.reserve(totalPts);
    for (const auto& spRing : screenRings)
    {
        flatPts.insert(flatPts.end(), spRing.begin(), spRing.end());
    }

    const int prevFillMode = dc.SetPolyFillMode(ALTERNATE);
    CPen pen(penStyle, penWidth, borderColor);
    CBrush brush(fillColor);
    CPen* pOldPen = dc.SelectObject(&pen);
    CBrush* pOldBrush = dc.SelectObject(&brush);

    if (screenRings.size() == 1)
    {
        dc.Polygon(flatPts.data(), static_cast<int>(flatPts.size()));
    }
    else
    {
        dc.PolyPolygon(flatPts.data(), polyCounts.data(), static_cast<int>(polyCounts.size()));
    }

    for (size_t r = 1; r < screenRings.size(); ++r)
    {
        const auto& holePts = screenRings[r];
        if (holePts.size() >= 2)
        {
            dc.MoveTo(holePts.back());
            for (const auto& hp : holePts)
            {
                dc.LineTo(hp);
            }
        }
    }

    if (bDrawHandles)
    {
        for (size_t r = 0; r < screenRings.size(); ++r)
        {
            CBrush ringHandleBrush((r == 0) ? handleColor : RGB(37, 99, 235));
            dc.SelectObject(&ringHandleBrush);
            for (const auto& sp : screenRings[r])
            {
                dc.Ellipse(sp.x - 4, sp.y - 4, sp.x + 4, sp.y + 4);
            }
        }
    }

    dc.SelectObject(pOldBrush);
    dc.SelectObject(pOldPen);
    dc.SetPolyFillMode(prevFillMode);
}

void COmniRouterCanvasCtrl::DrawDraftPolyline(CDC& dc, const TCanvasRing& pts) const
{
    if (pts.empty()) return;

    CPen draftPen(PS_SOLID, 2, RGB(5, 150, 105));
    CBrush draftBrush(RGB(16, 185, 129));
    CPen* pOldPen = dc.SelectObject(&draftPen);
    CBrush* pOldBrush = dc.SelectObject(&draftBrush);

    for (size_t i = 0; i < pts.size(); ++i)
    {
        const CPoint sp = MapToScreen(pts[i].first, pts[i].second);
        if (i == 0) dc.MoveTo(sp);
        else dc.LineTo(sp);
    }
    for (const auto& p : pts)
    {
        const CPoint sp = MapToScreen(p.first, p.second);
        dc.Ellipse(sp.x - 4, sp.y - 4, sp.x + 4, sp.y + 4);
    }

    dc.SelectObject(pOldBrush);
    dc.SelectObject(pOldPen);
}

void COmniRouterCanvasCtrl::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 0 || rc.Height() <= 0) return;

    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    memDC.FillSolidRect(&rc, RGB(248, 250, 252));

    if (!m_boundsRings.empty())
    {
        DrawMultiRingPolygon(
            memDC, m_boundsRings, PS_DASH, 1,
            RGB(100, 116, 139), RGB(241, 245, 249), false, RGB(220, 38, 38));
    }

    for (const auto& poly : m_refPolys)
    {
        if (!poly.rings.empty() && poly.rings.front().size() >= 3)
        {
            DrawMultiRingPolygon(
                memDC, poly.rings, PS_SOLID, poly.bIsAdded ? 2 : 1,
                poly.borderColor, poly.fillColor, false, RGB(220, 38, 38));
        }
    }

    if (!m_activeRings.empty())
    {
        DrawMultiRingPolygon(
            memDC, m_activeRings, PS_SOLID, 3,
            RGB(239, 68, 68), RGB(254, 240, 138), true, RGB(220, 38, 38));
    }

    if (!m_draftPts.empty())
    {
        DrawDraftPolyline(memDC, m_draftPts);
    }

    DrawRouteAndMarkers(memDC);

    // 在范围框上直接绘制无汉字工程尺寸标尺（顶部宽度 km + 右侧高度 km）
    if (!m_boundsRings.empty() && !m_boundsRings.front().empty())
    {
        double bMinX = m_boundsRings.front()[0].first;
        double bMaxX = bMinX;
        double bMinY = m_boundsRings.front()[0].second;
        double bMaxY = bMinY;
        for (const auto& p : m_boundsRings.front())
        {
            if (p.first < bMinX) bMinX = p.first;
            if (p.first > bMaxX) bMaxX = p.first;
            if (p.second < bMinY) bMinY = p.second;
            if (p.second > bMaxY) bMaxY = p.second;
        }
        const double centerLat = (bMinY + bMaxY) * 0.5;
        constexpr double kKmPerDegLat = 111.32;
        constexpr double kDegToRad = 0.01745329251994329577;
        const double widthKm = (bMaxX - bMinX) * kKmPerDegLat * ((std::max))(0.01, std::cos(centerLat * kDegToRad));
        const double heightKm = (bMaxY - bMinY) * kKmPerDegLat;

        const CPoint spTL = MapToScreen(bMinX, bMaxY);
        const CPoint spTR = MapToScreen(bMaxX, bMaxY);
        const CPoint spBR = MapToScreen(bMaxX, bMinY);

        CPen dimPen(PS_SOLID, 1, RGB(71, 85, 105));
        CBrush pillBrush(RGB(255, 255, 255));
        CPen* pOldDimPen = memDC.SelectObject(&dimPen);
        CBrush* pOldDimBrush = memDC.SelectObject(&pillBrush);
        const int oldBk = memDC.SetBkMode(TRANSPARENT);
        const COLORREF oldClr = memDC.SetTextColor(RGB(30, 41, 59));
        CFont dimFont;
        dimFont.CreatePointFont(78, _T("Segoe UI"));
        CFont* pOldFont = memDC.SelectObject(&dimFont);

        // 顶部水平标尺（宽度 km）
        const int dimY = ((std::max))(12, static_cast<int>(spTL.y - 10));
        if (spTR.x - spTL.x > 40)
        {
            memDC.MoveTo(spTL.x, dimY - 4); memDC.LineTo(spTL.x, dimY + 4);
            memDC.MoveTo(spTR.x, dimY - 4); memDC.LineTo(spTR.x, dimY + 4);
            memDC.MoveTo(spTL.x, dimY);     memDC.LineTo(spTR.x, dimY);

            CString strW;
            strW.Format(_T("%.1f km"), widthKm);
            const CSize szW = memDC.GetTextExtent(strW);
            const int halfW = (szW.cx / 2) + 8;
            const int halfH = (szW.cy / 2) + 4;
            const int midX = (spTL.x + spTR.x) / 2;
            CRect rcW(midX - halfW, dimY - halfH, midX + halfW, dimY + halfH);
            memDC.RoundRect(&rcW, CPoint(8, 8));
            memDC.DrawText(strW, &rcW, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        // 右侧垂直标尺（高度 km）
        const int dimX = ((std::min))(static_cast<int>(rc.Width() - 32), static_cast<int>(spTR.x + 10));
        if (spBR.y - spTR.y > 40)
        {
            memDC.MoveTo(dimX - 4, spTR.y); memDC.LineTo(dimX + 4, spTR.y);
            memDC.MoveTo(dimX - 4, spBR.y); memDC.LineTo(dimX + 4, spBR.y);
            memDC.MoveTo(dimX, spTR.y);     memDC.LineTo(dimX, spBR.y);

            CString strH;
            strH.Format(_T("%.1f km"), heightKm);
            const CSize szH = memDC.GetTextExtent(strH);
            const int halfW = (szH.cx / 2) + 8;
            const int halfH = (szH.cy / 2) + 4;
            const int midY = (spTR.y + spBR.y) / 2;
            int pillCx = dimX;
            if (pillCx + halfW > rc.Width() - 4) pillCx = rc.Width() - 4 - halfW;
            CRect rcH(pillCx - halfW, midY - halfH, pillCx + halfW, midY + halfH);
            memDC.RoundRect(&rcH, CPoint(8, 8));
            memDC.DrawText(strH, &rcH, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        memDC.SelectObject(pOldFont);
        memDC.SetTextColor(oldClr);
        memDC.SetBkMode(oldBk);
        memDC.SelectObject(pOldDimBrush);
        memDC.SelectObject(pOldDimPen);
    }

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}

void COmniRouterCanvasCtrl::OnLButtonDown(UINT nFlags, CPoint point)
{
    SetFocus();

    if (m_eMode == ECanvasMode::DrawPolygon)
    {
        m_draftPts.push_back(ScreenToMap(point));
        Invalidate();
    }
    else if (m_eMode == ECanvasMode::EditVertex)
    {
        int ringIdx = -1;
        int ptIdx = -1;
        if (HitTestActiveVertex(point, ringIdx, ptIdx, 8.0))
        {
            m_nDragRingIdx = ringIdx;
            m_nDragPtIdx = ptIdx;
            SetCapture();
        }
    }
    else if (m_eMode == ECanvasMode::SetStart)
    {
        m_ptStart = ScreenToMap(point);
        m_bHasStart = true;
        m_routePts.clear();
        Invalidate();
        if (GetParent())
        {
            GetParent()->SendMessage(WM_CANVAS_START_SET, 0, reinterpret_cast<LPARAM>(&m_ptStart));
        }
    }
    else if (m_eMode == ECanvasMode::SetEnd)
    {
        m_ptEnd = ScreenToMap(point);
        m_bHasEnd = true;
        m_routePts.clear();
        Invalidate();
        if (GetParent())
        {
            GetParent()->SendMessage(WM_CANVAS_END_SET, 0, reinterpret_cast<LPARAM>(&m_ptEnd));
        }
    }
    else if (m_eMode == ECanvasMode::None)
    {
        // 普通浏览模式下支持左键拖动平移地图
        m_bPanning = true;
        m_ptLastPan = point;
        SetCapture();
    }

    CStatic::OnLButtonDown(nFlags, point);
}

void COmniRouterCanvasCtrl::OnMouseMove(UINT nFlags, CPoint point)
{
    if (m_bPanning)
    {
        m_dOffsetX += (point.x - m_ptLastPan.x);
        m_dOffsetY += (point.y - m_ptLastPan.y);
        m_ptLastPan = point;
        Invalidate();
    }
    else if (m_eMode == ECanvasMode::EditVertex &&
        m_nDragRingIdx >= 0 && m_nDragRingIdx < static_cast<int>(m_activeRings.size()) &&
        m_nDragPtIdx >= 0 && m_nDragPtIdx < static_cast<int>(m_activeRings[m_nDragRingIdx].size()))
    {
        m_activeRings[m_nDragRingIdx][m_nDragPtIdx] = ScreenToMap(point);
        Invalidate();

        const CString strWkt = BuildMultiRingWkt(m_activeRings);
        if (!strWkt.IsEmpty() && GetParent())
        {
            GetParent()->SendMessage(WM_CANVAS_WKT_CHANGED, 0, reinterpret_cast<LPARAM>(strWkt.GetString()));
        }
    }

    CStatic::OnMouseMove(nFlags, point);
}

void COmniRouterCanvasCtrl::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_bPanning)
    {
        m_bPanning = false;
        if (GetCapture() == this)
        {
            ReleaseCapture();
        }
    }
    if (m_nDragRingIdx >= 0 || m_nDragPtIdx >= 0)
    {
        m_nDragRingIdx = -1;
        m_nDragPtIdx = -1;
        if (GetCapture() == this)
        {
            ReleaseCapture();
        }

        const CString strWkt = BuildMultiRingWkt(m_activeRings);
        if (!strWkt.IsEmpty() && GetParent())
        {
            GetParent()->SendMessage(WM_CANVAS_WKT_CHANGED, 1, reinterpret_cast<LPARAM>(strWkt.GetString()));
        }
    }

    CStatic::OnLButtonUp(nFlags, point);
}

void COmniRouterCanvasCtrl::OnRButtonDown(UINT nFlags, CPoint point)
{
    if (m_eMode == ECanvasMode::DrawPolygon && m_draftPts.size() >= 3)
    {
        const CString strWkt = BuildClosedWkt(m_draftPts);
        m_activeRings = { m_draftPts };
        m_draftPts.clear();
        Invalidate();

        if (GetParent())
        {
            GetParent()->SendMessage(WM_CANVAS_POLYGON_FINISHED, 0, reinterpret_cast<LPARAM>(strWkt.GetString()));
        }
    }

    CStatic::OnRButtonDown(nFlags, point);
}

void COmniRouterCanvasCtrl::OnMButtonDown(UINT nFlags, CPoint point)
{
    m_bPanning = true;
    m_ptLastPan = point;
    SetCapture();
    CStatic::OnMButtonDown(nFlags, point);
}

void COmniRouterCanvasCtrl::OnMButtonUp(UINT nFlags, CPoint point)
{
    if (m_bPanning)
    {
        m_bPanning = false;
        if (GetCapture() == this)
        {
            ReleaseCapture();
        }
    }
    CStatic::OnMButtonUp(nFlags, point);
}

BOOL COmniRouterCanvasCtrl::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    ScreenToClient(&pt);
    if (std::fabs(m_dScale) > 1e-15)
    {
        const double factor = (zDelta > 0) ? 1.15 : (1.0 / 1.15);
        const auto [mapX, mapY] = ScreenToMap(pt);

        constexpr double pad = 20.0;
        CRect rc;
        GetClientRect(&rc);

        m_dScale *= factor;
        m_dOffsetX = pt.x - pad - (mapX - m_dMinX) * m_dScale;
        m_dOffsetY = (mapY - m_dMinY) * m_dScale - (rc.Height() - pad - pt.y);

        Invalidate();
    }
    return CStatic::OnMouseWheel(nFlags, zDelta, pt);
}
void COmniRouterCanvasCtrl::SetStartPoint(double lon, double lat)
{
    m_ptStart = { lon, lat };
    m_bHasStart = true;
    m_routePts.clear();
    Invalidate();
}

void COmniRouterCanvasCtrl::SetEndPoint(double lon, double lat)
{
    m_ptEnd = { lon, lat };
    m_bHasEnd = true;
    m_routePts.clear();
    Invalidate();
}

void COmniRouterCanvasCtrl::SetRoutePath(const std::vector<TCanvasPoint>& routePts)
{
    m_routePts = routePts;
    Invalidate();
}

void COmniRouterCanvasCtrl::ClearRoutePath()
{
    if (!m_routePts.empty())
    {
        m_routePts.clear();
        Invalidate();
    }
}

void COmniRouterCanvasCtrl::ClearRouteAndPoints()
{
    m_bHasStart = false;
    m_bHasEnd = false;
    m_routePts.clear();
    Invalidate();
}

void COmniRouterCanvasCtrl::DrawRouteAndMarkers(CDC& dc) const
{
    if (m_routePts.size() >= 2)
    {
        std::vector<CPoint> screenPts;
        screenPts.reserve(m_routePts.size());
        for (const auto& pt : m_routePts)
        {
            screenPts.push_back(MapToScreen(pt.first, pt.second));
        }

        CPen routePen(PS_SOLID, 3, RGB(234, 88, 12));
        CPen* pOldPen = dc.SelectObject(&routePen);
        dc.MoveTo(screenPts.front());
        for (size_t i = 1; i < screenPts.size(); ++i)
        {
            dc.LineTo(screenPts[i]);
        }

        // 沿屏幕像素弧长等距绘制路线方向箭头（避开起终点图标）
        double totalLen = 0.0;
        for (size_t i = 1; i < screenPts.size(); ++i)
        {
            const double dx = static_cast<double>(screenPts[i].x - screenPts[i - 1].x);
            const double dy = static_cast<double>(screenPts[i].y - screenPts[i - 1].y);
            totalLen += std::hypot(dx, dy);
        }

        if (totalLen >= 35.0)
        {
            const double arrowSpacing = 70.0;
            const double endMargin = 24.0;
            const bool singleMidArrow = (totalLen < 2.0 * endMargin + arrowSpacing);
            double nextDist = singleMidArrow ? (totalLen * 0.5) : arrowSpacing;
            double accumDist = 0.0;

            CPen arrowPen(PS_SOLID, 1, RGB(255, 255, 255));
            CBrush arrowBrush(RGB(194, 65, 12));
            dc.SelectObject(&arrowPen);
            CBrush* pOldBrush = dc.SelectObject(&arrowBrush);

            for (size_t i = 1; i < screenPts.size(); ++i)
            {
                const double x0 = static_cast<double>(screenPts[i - 1].x);
                const double y0 = static_cast<double>(screenPts[i - 1].y);
                const double dx = static_cast<double>(screenPts[i].x - screenPts[i - 1].x);
                const double dy = static_cast<double>(screenPts[i].y - screenPts[i - 1].y);
                const double segLen = std::hypot(dx, dy);
                if (segLen < 1e-6)
                {
                    continue;
                }

                const double ux = dx / segLen;
                const double uy = dy / segLen;
                const double px = -uy;
                const double py = ux;

                while (nextDist <= accumDist + segLen)
                {
                    if (!singleMidArrow && nextDist > totalLen - endMargin)
                    {
                        break;
                    }
                    const double t = (nextDist - accumDist) / segLen;
                    const double cx = x0 + dx * t;
                    const double cy = y0 + dy * t;

                    CPoint arrowPts[3] = {
                        { static_cast<LONG>(std::lround(cx + ux * 9.0)),
                          static_cast<LONG>(std::lround(cy + uy * 9.0)) },
                        { static_cast<LONG>(std::lround(cx - ux * 7.0 + px * 7.5)),
                          static_cast<LONG>(std::lround(cy - uy * 7.0 + py * 7.5)) },
                        { static_cast<LONG>(std::lround(cx - ux * 7.0 - px * 7.5)),
                          static_cast<LONG>(std::lround(cy - uy * 7.0 - py * 7.5)) }
                    };
                    dc.Polygon(arrowPts, 3);

                    if (singleMidArrow)
                    {
                        nextDist = totalLen + 1.0;
                        break;
                    }
                    nextDist += arrowSpacing;
                }

                accumDist += segLen;
                if (singleMidArrow && nextDist > totalLen)
                {
                    break;
                }
            }

            dc.SelectObject(pOldBrush);
        }

        dc.SelectObject(pOldPen);
    }

    auto drawMarker = [&](const TCanvasPoint& pt, COLORREF primaryColor, COLORREF darkColor, bool isStartIcon) {
        const CPoint sp = MapToScreen(pt.first, pt.second);
        const int cx = sp.x;
        const int cy = sp.y - 16;

        // 底层定位针尖（指向精确坐标点）
        CPoint stemPts[3] = { { cx - 6, cy + 5 }, { cx + 6, cy + 5 }, { sp.x, sp.y } };
        CPen darkPen(PS_SOLID, 1, darkColor);
        CBrush primaryBrush(primaryColor);
        CBrush whiteBrush(RGB(255, 255, 255));
        CPen whiteBorderPen(PS_SOLID, 2, RGB(255, 255, 255));
        CPen* pOldPen = dc.SelectObject(&darkPen);
        CBrush* pOldBrush = dc.SelectObject(&primaryBrush);
        dc.Polygon(stemPts, 3);

        // 纯图形双色图标（不标注文字）：起点为绿色圆形+白圆心，终点为红色圆角方形+白方心
        dc.SelectObject(&whiteBorderPen);
        if (isStartIcon)
        {
            dc.Ellipse(cx - 10, cy - 10, cx + 10, cy + 10);
            dc.SelectObject(&darkPen);
            dc.SelectStockObject(NULL_BRUSH);
            dc.Ellipse(cx - 10, cy - 10, cx + 10, cy + 10);
            dc.SelectObject(&whiteBrush);
            dc.SelectStockObject(NULL_PEN);
            dc.Ellipse(cx - 4, cy - 4, cx + 4, cy + 4);
        }
        else
        {
            dc.RoundRect(cx - 10, cy - 10, cx + 10, cy + 10, 5, 5);
            dc.SelectObject(&darkPen);
            dc.SelectStockObject(NULL_BRUSH);
            dc.RoundRect(cx - 10, cy - 10, cx + 10, cy + 10, 5, 5);
            dc.SelectObject(&whiteBrush);
            dc.SelectStockObject(NULL_PEN);
            dc.Rectangle(cx - 4, cy - 4, cx + 4, cy + 4);
        }

        // 坐标锚点小圆点
        CBrush dotBrush(darkColor);
        dc.SelectObject(&whiteBorderPen);
        dc.SelectObject(&dotBrush);
        dc.Ellipse(sp.x - 3, sp.y - 3, sp.x + 3, sp.y + 3);

        dc.SelectObject(pOldBrush);
        dc.SelectObject(pOldPen);
    };

    if (m_bHasStart)
    {
        drawMarker(m_ptStart, RGB(16, 185, 129), RGB(6, 95, 70), true);
    }
    if (m_bHasEnd)
    {
        drawMarker(m_ptEnd, RGB(220, 38, 38), RGB(153, 27, 27), false);
    }
}
