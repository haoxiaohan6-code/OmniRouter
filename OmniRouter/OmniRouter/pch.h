// pch.h: OmniRouterDlg 预编译头
//
// 注意（本次拆分的核心约定）：
//   本工程是纯界面工程，预编译头在这里 **不再包含 GDAL/OGR，也不包含规划库
//   （MLRoutePlanner.h / MLGridModelBuilder.h）**。所有第三方依赖都被封装在
//   OmniRouterCore.dll 内部，界面层只认识 OmniRouterCoreApi.h 这一个头文件。

#ifndef PCH_H
#define PCH_H

#include "framework.h"

#endif  // PCH_H
