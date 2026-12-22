// ============================================================================
//  OmniRouterDlg.cpp
//  界面层：只负责控件、画布交互与文案。所有 GIS/规划逻辑都在 OmniRouterCore.dll。
//  本文件不包含 GDAL/OGR、OmniCore 规划库的任何头文件。
// ============================================================================

#include "pch.h"
#include "framework.h"
#include "OmniRouter.h"
#include "OmniRouterDlg.h"
#include "afxdialogex.h"

#include <vector>

IMPLEMENT_DYNAMIC(COmniRouterDlg, CDialogEx)

COmniRouterDlg::COmniRouterDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_OMNIROUTER_DIALOG, pParent)
{
}

COmniRouterDlg::~COmniRouterDlg()
{
}

void COmniRouterDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATIC_CANVAS, m_canvas);
    DDX_Control(pDX, IDC_COMBO_BG_TYPE, m_comboBgType);
    DDX_Control(pDX, IDC_COMBO_RANGE_KM, m_comboRangeKm);
    DDX_Control(pDX, IDC_COMBO_OBS_TYPE, m_comboObsType);
    DDX_Control(pDX, IDC_LIST_FEATURES, m_listFeatures);
}

BEGIN_MESSAGE_MAP(COmniRouterDlg, CDialogEx)
    ON_WM_DESTROY()
    ON_WM_DRAWITEM()
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(IDC_BTN_DRAW_MODE, &COmniRouterDlg::OnBnClickedBtnDrawMode)
    ON_BN_CLICKED(IDC_BTN_EDIT_VERT_MODE, &COmniRouterDlg::OnBnClickedBtnEditVertMode)
    ON_BN_CLICKED(IDC_BTN_FIT_VIEW, &COmniRouterDlg::OnBnClickedBtnFitView)
    ON_BN_CLICKED(IDC_BTN_SET_START, &COmniRouterDlg::OnBnClickedBtnSetStart)
    ON_BN_CLICKED(IDC_BTN_SET_END, &COmniRouterDlg::OnBnClickedBtnSetEnd)
    ON_BN_CLICKED(IDC_BTN_PLAN_ROUTE, &COmniRouterDlg::OnBnClickedBtnPlanRoute)
    ON_BN_CLICKED(IDC_BTN_CLEAR_ROUTE, &COmniRouterDlg::OnBnClickedBtnClearRoute)
    ON_CBN_SELCHANGE(IDC_COMBO_BG_TYPE, &COmniRouterDlg::OnCbnSelchangeComboBgType)
    ON_CBN_SELCHANGE(IDC_COMBO_RANGE_KM, &COmniRouterDlg::OnCbnSelchangeComboRangeKm)
    ON_CBN_SELCHANGE(IDC_COMBO_OBS_TYPE, &COmniRouterDlg::OnCbnSelchangeComboObsType)
    ON_BN_CLICKED(IDC_BTN_RESET_RANDOM, &COmniRouterDlg::OnBnClickedBtnResetRandom)
    ON_BN_CLICKED(IDC_BTN_DELETE, &COmniRouterDlg::OnBnClickedBtnDelete)
    ON_NOTIFY(NM_CLICK, IDC_LIST_FEATURES, &COmniRouterDlg::OnNMClickListFeatures)
    ON_MESSAGE(COmniRouterCanvasCtrl::WM_CANVAS_WKT_CHANGED, &COmniRouterDlg::OnCanvasWktChanged)
    ON_MESSAGE(COmniRouterCanvasCtrl::WM_CANVAS_POLYGON_FINISHED, &COmniRouterDlg::OnCanvasPolygonFinished)
    ON_MESSAGE(COmniRouterCanvasCtrl::WM_CANVAS_START_SET, &COmniRouterDlg::OnCanvasStartSet)
    ON_MESSAGE(COmniRouterCanvasCtrl::WM_CANVAS_END_SET, &COmniRouterDlg::OnCanvasEndSet)
END_MESSAGE_MAP()

// ---------------------------------------------------------------------------
// 小工具
// ---------------------------------------------------------------------------

std::int64_t COmniRouterDlg::ParseFid(const CString& strText)
{
    return static_cast<std::int64_t>(_wcstoi64(strText.GetString(), nullptr, 10));
}

void COmniRouterDlg::ToCanvasRings(const std::vector<omnirouter::GeoRing>& ringsIn,
                                   std::vector<TCanvasRing>& ringsOut)
{
    ringsOut.clear();
    ringsOut.reserve(ringsIn.size());
    for (const auto& ringIn : ringsIn)
    {
        TCanvasRing ringOut;
        ringOut.reserve(ringIn.points.size());
        for (const auto& pt : ringIn.points)
        {
            ringOut.emplace_back(pt.lon, pt.lat);
        }
        ringsOut.push_back(std::move(ringOut));
    }
}

omnirouter::BackgroundShape COmniRouterDlg::GetSelectedBackgroundShape() const
{
    const int nSel = m_comboBgType.GetCurSel();
    if (nSel >= 0 && nSel <= 2)
    {
        return static_cast<omnirouter::BackgroundShape>(nSel);
    }
    return m_engine.GetBackgroundShape();
}

omnirouter::ObstacleMode COmniRouterDlg::GetSelectedObstacleMode() const
{
    const int nSel = m_comboObsType.GetCurSel();
    if (nSel >= 0 && nSel <= 4)
    {
        return static_cast<omnirouter::ObstacleMode>(nSel);
    }
    return m_engine.GetObstacleMode();
}

double COmniRouterDlg::GetSelectedRangeKm() const
{
    const int nSel = m_comboRangeKm.GetCurSel();
    if (nSel >= 0)
    {
        return static_cast<double>(m_comboRangeKm.GetItemData(nSel));
    }
    return 0.0;
}

// ---------------------------------------------------------------------------
// 状态提示
// ---------------------------------------------------------------------------

void COmniRouterDlg::UpdateRouteStatusText(const CString& strText, int nTone /*= 0*/)
{
    // nTone: 0=默认琥珀提示, 1=成功(绿), 2=警告/失败(红), 3=进行中/交互(蓝)
    if (nTone == 1)
    {
        m_crRouteInfoText = RGB(22, 101, 52);
        m_crRouteInfoBg = RGB(220, 252, 231);
    }
    else if (nTone == 2)
    {
        m_crRouteInfoText = RGB(153, 27, 27);
        m_crRouteInfoBg = RGB(254, 226, 226);
    }
    else if (nTone == 3)
    {
        m_crRouteInfoText = RGB(30, 64, 175);
        m_crRouteInfoBg = RGB(219, 234, 254);
    }
    else
    {
        m_crRouteInfoText = RGB(154, 52, 18);
        m_crRouteInfoBg = RGB(255, 237, 213);
    }

    if (m_brushRouteInfoBg.GetSafeHandle())
    {
        m_brushRouteInfoBg.DeleteObject();
    }
    m_brushRouteInfoBg.CreateSolidBrush(m_crRouteInfoBg);

    if (CWnd* pCtrl = GetDlgItem(IDC_STATIC_ROUTE_INFO))
    {
        pCtrl->SetWindowText(strText);
        pCtrl->Invalidate(TRUE);
    }
}

void COmniRouterDlg::MarkTopoUiDirty(const CString& strHint)
{
    // 障碍物/背景面变更：清除旧航迹并提示"规划时将重建拓扑"
    m_canvas.ClearRoutePath();
    UpdateRouteStatusText(strHint);
}

// ---------------------------------------------------------------------------
// 引擎 -> 画布 / 列表
// ---------------------------------------------------------------------------

void COmniRouterDlg::SyncBoundsRingToCanvas()
{
    std::vector<omnirouter::GeoRing> ringsIn;
    if (m_engine.GetBackgroundRings(ringsIn) && !ringsIn.empty())
    {
        std::vector<TCanvasRing> ringsOut;
        ToCanvasRings(ringsIn, ringsOut);
        m_canvas.SetBoundsRings(ringsOut);
    }
    else
    {
        m_canvas.SetBoundsRings({});
    }
}

void COmniRouterDlg::SyncCanvasFromLayer(bool bFitView)
{
    SyncBoundsRingToCanvas();

    std::vector<omnirouter::StyledPolygon> polysIn;
    m_engine.GetStyledPolygons(polysIn);

    std::vector<SCanvasPolygon> polys;
    polys.reserve(polysIn.size());
    for (const auto& item : polysIn)
    {
        SCanvasPolygon poly;
        ToCanvasRings(item.rings, poly.rings);
        if (poly.rings.empty())
        {
            continue;
        }
        poly.borderColor = static_cast<COLORREF>(item.borderColor);
        poly.fillColor = static_cast<COLORREF>(item.fillColor);
        poly.bIsAdded = item.added;
        polys.push_back(std::move(poly));
    }

    m_canvas.SetStyledPolygons(polys, bFitView);
}

void COmniRouterDlg::RefreshFeatureList()
{
    m_listFeatures.DeleteAllItems();

    std::vector<omnirouter::FeatureInfo> features;
    m_engine.GetFeatures(features);

    int nRow = 0;
    for (const auto& info : features)
    {
        CString strFid;
        strFid.Format(_T("%lld"), static_cast<long long>(info.fid));

        CString strName(info.name.c_str());
        CString strArea;
        strArea.Format(_T("%.6f"), info.area);

        m_listFeatures.InsertItem(nRow, strFid);
        m_listFeatures.SetItemText(nRow, 1, strName);
        m_listFeatures.SetItemText(nRow, 2, strArea);
        ++nRow;
    }
}

void COmniRouterDlg::SelectFirstFeatureToEditor()
{
    if (m_listFeatures.GetItemCount() > 0)
    {
        m_listFeatures.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        LoadFeatureToCanvasRingByFid(ParseFid(m_listFeatures.GetItemText(0, 0)));
    }
    else
    {
        m_canvas.SetActiveRings({});
    }
}

void COmniRouterDlg::LoadFeatureToCanvasRingByFid(std::int64_t nFid)
{
    std::vector<omnirouter::GeoRing> ringsIn;
    if (!m_engine.GetFeatureRings(nFid, ringsIn) || ringsIn.empty())
    {
        m_canvas.SetActiveRings({});
        return;
    }

    std::vector<TCanvasRing> ringsOut;
    ToCanvasRings(ringsIn, ringsOut);
    m_canvas.SetActiveRings(ringsOut);
}

// ---------------------------------------------------------------------------
// 初始化 / 退出
// ---------------------------------------------------------------------------

BOOL COmniRouterDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    m_comboBgType.ResetContent();
    m_comboBgType.AddString(_T("矩形（默认）"));
    m_comboBgType.AddString(_T("椭圆形"));
    m_comboBgType.AddString(_T("不规则多边形"));

    // 核心库初始化：GDAL 注册、工作区目录、配置 ini、AutoFaces.shp、剩余面 SHP
    std::wstring strInitErr;
    if (!m_engine.Initialize(&strInitErr))
    {
        if (!strInitErr.empty())
        {
            AfxMessageBox(strInitErr.c_str(), MB_ICONERROR);
        }
    }
    m_configIniPath = m_engine.GetConfigIniPath();

    m_comboBgType.SetCurSel(static_cast<int>(m_engine.GetBackgroundShape()));

    static const int kRangeOptionsKm[] = { 1, 3, 5, 10, 20, 50 };
    m_comboRangeKm.ResetContent();
    for (int km : kRangeOptionsKm)
    {
        CString strLabel;
        strLabel.Format(_T("%d公里"), km);
        const int idx = m_comboRangeKm.AddString(strLabel);
        m_comboRangeKm.SetItemData(idx, static_cast<DWORD_PTR>(km));
    }
    m_comboRangeKm.SetCurSel(4);  // 默认选中 20 公里
    ::SendMessage(m_comboRangeKm.GetSafeHwnd(), CB_SETMINVISIBLE, 6, 0);

    m_comboObsType.ResetContent();
    m_comboObsType.AddString(_T("均匀矩形障碍物"));
    m_comboObsType.AddString(_T("均匀圆形障碍物"));
    m_comboObsType.AddString(_T("均匀椭圆障碍物"));
    m_comboObsType.AddString(_T("随机混合障碍物"));
    m_comboObsType.AddString(_T("随机多边形障碍物"));
    m_comboObsType.SetCurSel(static_cast<int>(m_engine.GetObstacleMode()));
    ::SendMessage(m_comboObsType.GetSafeHwnd(), CB_SETMINVISIBLE, 6, 0);

    m_listFeatures.SetExtendedStyle(
        m_listFeatures.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_listFeatures.InsertColumn(0, _T("FID"), LVCFMT_LEFT, 45);
    m_listFeatures.InsertColumn(1, _T("名称"), LVCFMT_LEFT, 85);
    m_listFeatures.InsertColumn(2, _T("面积"), LVCFMT_RIGHT, 120);

    RefreshFeatureList();
    SelectFirstFeatureToEditor();
    SyncBoundsRingToCanvas();
    m_canvas.FitToData();
    SyncCanvasFromLayer(true);

    // 突出显示【规划路径】按钮与【路径状态提示】标签
    if (CFont* pBaseFont = GetFont())
    {
        LOGFONT lf = {};
        pBaseFont->GetLogFont(&lf);
        lf.lfWeight = FW_BOLD;
        m_fontPlanBtn.CreateFontIndirect(&lf);
        m_fontRouteInfo.CreateFontIndirect(&lf);
    }
    if (CWnd* pPlanBtn = GetDlgItem(IDC_BTN_PLAN_ROUTE))
    {
        pPlanBtn->ModifyStyle(0, BS_OWNERDRAW);
        if (m_fontPlanBtn.GetSafeHandle())
        {
            pPlanBtn->SetFont(&m_fontPlanBtn);
        }
    }
    if (CWnd* pRouteInfo = GetDlgItem(IDC_STATIC_ROUTE_INFO))
    {
        pRouteInfo->ModifyStyle(0, SS_CENTERIMAGE);
        pRouteInfo->ModifyStyleEx(0, WS_EX_STATICEDGE);
        if (m_fontRouteInfo.GetSafeHandle())
        {
            pRouteInfo->SetFont(&m_fontRouteInfo);
        }
    }
    m_brushRouteInfoBg.CreateSolidBrush(m_crRouteInfoBg);

    LoadRoutePointsConfig();
    return TRUE;
}

void COmniRouterDlg::OnDestroy()
{
    SaveRoutePointsConfig();
    m_engine.Shutdown(true);
    CDialogEx::OnDestroy();
}

// ---------------------------------------------------------------------------
// 下拉框
// ---------------------------------------------------------------------------

void COmniRouterDlg::OnCbnSelchangeComboRangeKm()
{
    // 仅记录下拉选择，不立即修改背景面；点击"重置场地"时统一生效
}

void COmniRouterDlg::OnCbnSelchangeComboBgType()
{
    // 仅记录下拉选择，不立即修改背景面；点击"重置场地"时统一生效
}

void COmniRouterDlg::OnCbnSelchangeComboObsType()
{
    m_engine.SetObstacleMode(GetSelectedObstacleMode());
}

// ---------------------------------------------------------------------------
// 按钮
// ---------------------------------------------------------------------------

void COmniRouterDlg::OnBnClickedBtnDrawMode()
{
    m_canvas.SetMode(ECanvasMode::DrawPolygon);
    AfxMessageBox(_T("画多边形模式：左键逐点添加顶点，右键闭合后自动保存障碍物并加入右侧列表。"),
                  MB_ICONINFORMATION);
}

void COmniRouterDlg::OnBnClickedBtnEditVertMode()
{
    const int nSel = m_listFeatures.GetNextItem(-1, LVNI_SELECTED);
    if (nSel < 0)
    {
        return;
    }
    LoadFeatureToCanvasRingByFid(ParseFid(m_listFeatures.GetItemText(nSel, 0)));
    m_canvas.SetMode(ECanvasMode::EditVertex);
    AfxMessageBox(_T("顶点修改模式：支持拖拽外环及孔洞顶点修改坐标，松开鼠标时自动保存当前选中要素至 SHP。"),
                  MB_ICONINFORMATION);
}

void COmniRouterDlg::OnBnClickedBtnFitView()
{
    m_canvas.FitToData();
}

void COmniRouterDlg::OnBnClickedBtnResetRandom()
{
    // 按当前下拉框已选的背景形状、范围大小与障碍物模式重置（不改变地图比例尺/视图偏移）
    const omnirouter::BackgroundShape eShape = GetSelectedBackgroundShape();
    const omnirouter::ObstacleMode eMode = GetSelectedObstacleMode();
    const double dRangeKm = GetSelectedRangeKm();

    const int nPlaced = m_engine.RegenerateObstacles(eMode, eShape, dRangeKm, true);

    SyncBoundsRingToCanvas();
    RefreshFeatureList();
    SelectFirstFeatureToEditor();
    SyncCanvasFromLayer(false);
    MarkTopoUiDirty(CString(m_engine.GetLastHint().c_str()));

    if (nPlaced <= 0)
    {
        const std::wstring strErr = m_engine.GetLastError();
        AfxMessageBox(strErr.empty() ? _T("未能生成障碍物面。") : strErr.c_str(), MB_ICONERROR);
    }
    else if (nPlaced < 16)
    {
        CString strMsg;
        strMsg.Format(_T("本次共成功生成 %d / 16 个障碍物面（当前列表共 %d 条）。"),
                      nPlaced, m_listFeatures.GetItemCount());
        AfxMessageBox(strMsg, MB_ICONINFORMATION);
    }
}

void COmniRouterDlg::OnBnClickedBtnDelete()
{
    const int nSel = m_listFeatures.GetNextItem(-1, LVNI_SELECTED);
    if (nSel < 0)
    {
        AfxMessageBox(_T("请先在要素列表中选择要删除的障碍物面。"), MB_ICONINFORMATION);
        return;
    }
    const std::int64_t nFid = ParseFid(m_listFeatures.GetItemText(nSel, 0));

    if (!m_engine.DeleteObstacle(nFid))
    {
        AfxMessageBox(m_engine.GetLastError().c_str(), MB_ICONERROR);
        return;
    }

    MarkTopoUiDirty(CString(m_engine.GetLastHint().c_str()));
    RefreshFeatureList();
    SyncCanvasFromLayer(false);
    m_canvas.SetActiveRings({});
}

void COmniRouterDlg::OnNMClickListFeatures(NMHDR* pNMHDR, LRESULT* pResult)
{
    const auto* pItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pItem && pItem->iItem >= 0)
    {
        LoadFeatureToCanvasRingByFid(ParseFid(m_listFeatures.GetItemText(pItem->iItem, 0)));
    }
    else
    {
        m_canvas.SetActiveRings({});
    }
    *pResult = 0;
}

// ---------------------------------------------------------------------------
// 画布交互回调
// ---------------------------------------------------------------------------

LRESULT COmniRouterDlg::OnCanvasPolygonFinished(WPARAM /*wParam*/, LPARAM lParam)
{
    const wchar_t* pszWkt = reinterpret_cast<const wchar_t*>(lParam);
    if (!pszWkt)
    {
        return 0;
    }

    const std::int64_t nNewFid = m_engine.AddObstacleFromWkt(pszWkt, L"Obstacle");
    if (nNewFid < 0)
    {
        AfxMessageBox(m_engine.GetLastError().c_str(), MB_ICONWARNING);
        return 0;
    }

    MarkTopoUiDirty(CString(m_engine.GetLastHint().c_str()));
    RefreshFeatureList();
    SyncCanvasFromLayer(false);
    LoadFeatureToCanvasRingByFid(nNewFid);

    for (int i = 0; i < m_listFeatures.GetItemCount(); ++i)
    {
        if (ParseFid(m_listFeatures.GetItemText(i, 0)) == nNewFid)
        {
            m_listFeatures.SetItemState(i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            break;
        }
    }
    return 0;
}

LRESULT COmniRouterDlg::OnCanvasWktChanged(WPARAM wParam, LPARAM lParam)
{
    const wchar_t* pszWkt = reinterpret_cast<const wchar_t*>(lParam);
    if (!pszWkt || wParam != 1)
    {
        return 0;
    }

    const int nSel = m_listFeatures.GetNextItem(-1, LVNI_SELECTED);
    if (nSel < 0)
    {
        return 0;
    }

    const std::int64_t nFid = ParseFid(m_listFeatures.GetItemText(nSel, 0));
    const std::wstring strName(m_listFeatures.GetItemText(nSel, 1).GetString());

    if (!m_engine.UpdateObstacleFromWkt(nFid, strName, pszWkt))
    {
        const std::wstring strErr = m_engine.GetLastError();
        if (!strErr.empty())
        {
            UpdateRouteStatusText(CString(strErr.c_str()), 2);
        }
    }

    MarkTopoUiDirty(CString(m_engine.GetLastHint().c_str()));
    RefreshFeatureList();
    SyncCanvasFromLayer(false);
    return 0;
}

// ---------------------------------------------------------------------------
// 路径规划
// ---------------------------------------------------------------------------

void COmniRouterDlg::OnBnClickedBtnSetStart()
{
    m_canvas.SetMode(ECanvasMode::SetStart);
    UpdateRouteStatusText(_T("请在画布左键点击设置起点"), 3);
}

void COmniRouterDlg::OnBnClickedBtnSetEnd()
{
    m_canvas.SetMode(ECanvasMode::SetEnd);
    UpdateRouteStatusText(_T("请在画布左键点击设置终点"), 3);
}

void COmniRouterDlg::SaveRoutePointsConfig() const
{
    if (m_configIniPath.empty())
    {
        return;
    }
    const bool bHasStart = m_canvas.HasStartPoint();
    const bool bHasEnd = m_canvas.HasEndPoint();
    ::WritePrivateProfileString(_T("Route"), _T("HasStart"), bHasStart ? _T("1") : _T("0"),
                                m_configIniPath.c_str());
    ::WritePrivateProfileString(_T("Route"), _T("HasEnd"), bHasEnd ? _T("1") : _T("0"),
                                m_configIniPath.c_str());
    if (bHasStart)
    {
        const TCanvasPoint pt = m_canvas.GetStartPoint();
        CString strLon, strLat;
        strLon.Format(_T("%.9f"), pt.first);
        strLat.Format(_T("%.9f"), pt.second);
        ::WritePrivateProfileString(_T("Route"), _T("StartLon"), strLon, m_configIniPath.c_str());
        ::WritePrivateProfileString(_T("Route"), _T("StartLat"), strLat, m_configIniPath.c_str());
    }
    if (bHasEnd)
    {
        const TCanvasPoint pt = m_canvas.GetEndPoint();
        CString strLon, strLat;
        strLon.Format(_T("%.9f"), pt.first);
        strLat.Format(_T("%.9f"), pt.second);
        ::WritePrivateProfileString(_T("Route"), _T("EndLon"), strLon, m_configIniPath.c_str());
        ::WritePrivateProfileString(_T("Route"), _T("EndLat"), strLat, m_configIniPath.c_str());
    }
}

void COmniRouterDlg::LoadRoutePointsConfig()
{
    if (m_configIniPath.empty())
    {
        return;
    }
    const bool bHasStart =
        (::GetPrivateProfileInt(_T("Route"), _T("HasStart"), 0, m_configIniPath.c_str()) != 0);
    const bool bHasEnd =
        (::GetPrivateProfileInt(_T("Route"), _T("HasEnd"), 0, m_configIniPath.c_str()) != 0);
    TCHAR szBuf[64] = { 0 };
    if (bHasStart)
    {
        ::GetPrivateProfileString(_T("Route"), _T("StartLon"), _T(""), szBuf, _countof(szBuf),
                                  m_configIniPath.c_str());
        const double lon = _ttof(szBuf);
        ::GetPrivateProfileString(_T("Route"), _T("StartLat"), _T(""), szBuf, _countof(szBuf),
                                  m_configIniPath.c_str());
        const double lat = _ttof(szBuf);
        m_canvas.SetStartPoint(lon, lat);
    }
    if (bHasEnd)
    {
        ::GetPrivateProfileString(_T("Route"), _T("EndLon"), _T(""), szBuf, _countof(szBuf),
                                  m_configIniPath.c_str());
        const double lon = _ttof(szBuf);
        ::GetPrivateProfileString(_T("Route"), _T("EndLat"), _T(""), szBuf, _countof(szBuf),
                                  m_configIniPath.c_str());
        const double lat = _ttof(szBuf);
        m_canvas.SetEndPoint(lon, lat);
    }
    if (bHasStart && bHasEnd)
    {
        UpdateRouteStatusText(_T("已加载上次起终点"));
    }
    else if (bHasStart)
    {
        UpdateRouteStatusText(_T("已加载起点，请设置终点"));
    }
    else if (bHasEnd)
    {
        UpdateRouteStatusText(_T("已加载终点，请设置起点"));
    }
}

void COmniRouterDlg::OnBnClickedBtnClearRoute()
{
    m_canvas.ClearRouteAndPoints();
    SaveRoutePointsConfig();
    m_canvas.SetMode(ECanvasMode::None);
    UpdateRouteStatusText(_T("未设置起终点"));
}

LRESULT COmniRouterDlg::OnCanvasStartSet(WPARAM /*wParam*/, LPARAM lParam)
{
    if (const auto* pt = reinterpret_cast<const TCanvasPoint*>(lParam))
    {
        SaveRoutePointsConfig();
        CString msg;
        msg.Format(_T("起点: %.5f, %.5f"), pt->first, pt->second);
        UpdateRouteStatusText(msg);
    }
    m_canvas.SetMode(ECanvasMode::None);
    return 0;
}

LRESULT COmniRouterDlg::OnCanvasEndSet(WPARAM /*wParam*/, LPARAM lParam)
{
    if (const auto* pt = reinterpret_cast<const TCanvasPoint*>(lParam))
    {
        SaveRoutePointsConfig();
        CString msg;
        msg.Format(_T("终点: %.5f, %.5f"), pt->first, pt->second);
        UpdateRouteStatusText(msg);
    }
    m_canvas.SetMode(ECanvasMode::None);
    return 0;
}

void COmniRouterDlg::OnBnClickedBtnPlanRoute()
{
    if (!m_canvas.HasStartPoint() || !m_canvas.HasEndPoint())
    {
        AfxMessageBox(_T("请先设置起点和终点。"), MB_ICONWARNING);
        return;
    }

    CWaitCursor wait;

    const TCanvasPoint ptStart = m_canvas.GetStartPoint();
    const TCanvasPoint ptEnd = m_canvas.GetEndPoint();

    omnirouter::GeoPoint start;
    start.lon = ptStart.first;
    start.lat = ptStart.second;

    omnirouter::GeoPoint end;
    end.lon = ptEnd.first;
    end.lat = ptEnd.second;

    // 拓扑重建、MLRF 模型、路径求解全部在 DLL 内完成
    const omnirouter::RouteResult result = m_engine.PlanRoute(start, end);

    if (result.status == omnirouter::RouteStatus::Success && !result.path.empty())
    {
        std::vector<TCanvasPoint> routePts;
        routePts.reserve(result.path.size());
        for (const auto& pt : result.path)
        {
            routePts.emplace_back(pt.lon, pt.lat);
        }
        m_canvas.SetRoutePath(routePts);
        UpdateRouteStatusText(CString(result.message.c_str()), 1);
    }
    else
    {
        m_canvas.ClearRoutePath();
        UpdateRouteStatusText(CString(result.message.c_str()), 2);
        AfxMessageBox(CString(result.message.c_str()), MB_ICONWARNING);
    }
}

// ---------------------------------------------------------------------------
// 自绘按钮 / 状态标签配色
// ---------------------------------------------------------------------------

void COmniRouterDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    if (nIDCtl == IDC_BTN_PLAN_ROUTE && lpDrawItemStruct && lpDrawItemStruct->CtlType == ODT_BUTTON)
    {
        CDC dc;
        dc.Attach(lpDrawItemStruct->hDC);

        CRect rc(lpDrawItemStruct->rcItem);
        const bool bPressed = (lpDrawItemStruct->itemState & ODS_SELECTED) != 0;
        const bool bDisabled = (lpDrawItemStruct->itemState & ODS_DISABLED) != 0;
        const bool bFocused = (lpDrawItemStruct->itemState & ODS_FOCUS) != 0;

        COLORREF crFill = RGB(234, 88, 12);  // 主行动橙（与规划航迹颜色呼应）
        COLORREF crBorder = RGB(194, 65, 12);
        if (bDisabled)
        {
            crFill = RGB(203, 213, 225);
            crBorder = RGB(148, 163, 184);
        }
        else if (bPressed)
        {
            crFill = RGB(194, 65, 12);
            crBorder = RGB(154, 52, 18);
        }

        CBrush brush(crFill);
        CPen pen(PS_SOLID, 1, crBorder);
        CBrush* pOldBrush = dc.SelectObject(&brush);
        CPen* pOldPen = dc.SelectObject(&pen);
        dc.RoundRect(&rc, CPoint(6, 6));

        CString strText;
        GetDlgItemText(nIDCtl, strText);
        CFont* pOldFont = m_fontPlanBtn.GetSafeHandle() ? dc.SelectObject(&m_fontPlanBtn) : nullptr;
        dc.SetBkMode(TRANSPARENT);
        dc.SetTextColor(bDisabled ? RGB(100, 116, 139) : RGB(255, 255, 255));
        if (bPressed)
        {
            rc.OffsetRect(1, 1);
        }
        dc.DrawText(strText, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (bFocused && !bDisabled)
        {
            CRect rcFocus = lpDrawItemStruct->rcItem;
            rcFocus.DeflateRect(3, 3);
            dc.DrawFocusRect(&rcFocus);
        }

        if (pOldFont)
        {
            dc.SelectObject(pOldFont);
        }
        dc.SelectObject(pOldPen);
        dc.SelectObject(pOldBrush);
        dc.Detach();
        return;
    }

    CDialogEx::OnDrawItem(nIDCtl, lpDrawItemStruct);
}

HBRUSH COmniRouterDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd && pWnd->GetDlgCtrlID() == IDC_STATIC_ROUTE_INFO)
    {
        pDC->SetTextColor(m_crRouteInfoText);
        pDC->SetBkColor(m_crRouteInfoBg);
        if (m_brushRouteInfoBg.GetSafeHandle())
        {
            return static_cast<HBRUSH>(m_brushRouteInfoBg.GetSafeHandle());
        }
    }
    return hbr;
}
