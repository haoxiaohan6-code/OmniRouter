#pragma once

#include <afxcmn.h>
#include <vector>
#include <string>

#include "resource.h"
#include "OmniRouterCanvasCtrl.h"

// 界面层唯一允许包含的 OmniRouter 头文件：不含 GDAL/OGR、规划库、MFC 之外任何第三方声明
#include "OmniRouterCoreApi.h"

// 障碍物面编辑与路径规划对话框（纯界面，全部业务逻辑在 OmniRouterCore.dll 内）
class COmniRouterDlg : public CDialogEx
{
    DECLARE_DYNAMIC(COmniRouterDlg)

public:
    explicit COmniRouterDlg(CWnd* pParent = nullptr);
    virtual ~COmniRouterDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_OMNIROUTER_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK() override {}

    afx_msg void OnDestroy();
    afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnBnClickedBtnDrawMode();
    afx_msg void OnBnClickedBtnEditVertMode();
    afx_msg void OnBnClickedBtnFitView();
    afx_msg void OnBnClickedBtnSetStart();
    afx_msg void OnBnClickedBtnSetEnd();
    afx_msg void OnBnClickedBtnPlanRoute();
    afx_msg void OnBnClickedBtnClearRoute();
    afx_msg void OnCbnSelchangeComboBgType();
    afx_msg void OnCbnSelchangeComboRangeKm();
    afx_msg void OnCbnSelchangeComboObsType();
    afx_msg void OnBnClickedBtnResetRandom();
    afx_msg void OnBnClickedBtnDelete();
    afx_msg void OnNMClickListFeatures(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg LRESULT OnCanvasWktChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCanvasPolygonFinished(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCanvasStartSet(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnCanvasEndSet(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    // ---- 控件 -------------------------------------------------------------
    COmniRouterCanvasCtrl m_canvas;
    CComboBox m_comboBgType;
    CComboBox m_comboRangeKm;
    CComboBox m_comboObsType;
    CListCtrl m_listFeatures;
    CFont m_fontPlanBtn;
    CFont m_fontRouteInfo;
    CBrush m_brushRouteInfoBg;
    COLORREF m_crRouteInfoText = RGB(180, 83, 9);
    COLORREF m_crRouteInfoBg = RGB(255, 247, 237);

    // ---- 核心引擎（DLL）--------------------------------------------------
    omnirouter::COmniRouterEngine m_engine;
    std::wstring m_configIniPath;

    // ---- 界面辅助 ---------------------------------------------------------
    omnirouter::BackgroundShape GetSelectedBackgroundShape() const;
    omnirouter::ObstacleMode GetSelectedObstacleMode() const;
    double GetSelectedRangeKm() const;

    void UpdateRouteStatusText(const CString& strText, int nTone = 0);
    void MarkTopoUiDirty(const CString& strHint);

    void SyncBoundsRingToCanvas();
    void SyncCanvasFromLayer(bool bFitView);
    void RefreshFeatureList();
    void SelectFirstFeatureToEditor();
    void LoadFeatureToCanvasRingByFid(std::int64_t nFid);

    void SaveRoutePointsConfig() const;
    void LoadRoutePointsConfig();

    static std::int64_t ParseFid(const CString& strText);
    static void ToCanvasRings(const std::vector<omnirouter::GeoRing>& ringsIn,
                             std::vector<TCanvasRing>& ringsOut);
};
