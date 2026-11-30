#ifndef WINFRAMELESS_EXPORT_H
#define WINFRAMELESS_EXPORT_H

#include <QtGlobal>

// 符号导出宏：静态库与非 Windows 平台下展开为空，动态库构建（BUILD_SHARED_LIBS=ON）
// 时由 CMake 定义 WINFRAMELESS_SHARED；库自身编译时额外定义 WINFRAMELESS_LIBRARY。
// 单独成文件是为了让两个公开头文件都能引用，而不必互相包含。
#if defined(WINFRAMELESS_SHARED)
#  if defined(WINFRAMELESS_LIBRARY)
#    define WINFRAMELESS_EXPORT Q_DECL_EXPORT
#  else
#    define WINFRAMELESS_EXPORT Q_DECL_IMPORT
#  endif
#else
#  define WINFRAMELESS_EXPORT
#endif

#endif // WINFRAMELESS_EXPORT_H
