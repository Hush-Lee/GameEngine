// LogMacros.hpp：宏只为编译期剥离存在，Debug 下是普通转发。
// 宏不能从 C++ module 导出，所以这个文件必须保持普通头文件。
#pragma once

// 在调用点捕获位置，避免 Logger::log 的参数包后面跟 source_location 默认参数。
#define ENGINE_LOG_AT(logger, level, ...)                                      \
	(logger).log(level,                                                    \
	             ::engine::log::SourceLocation{__FILE__, __LINE__, __func__}, \
	             __VA_ARGS__)

#ifdef NDEBUG
#define ENGINE_LOG_TRACE(...) ((void)0) // Release 里 Trace/Debug 不进二进制
#define ENGINE_LOG_DEBUG(...) ((void)0)
#define APP_LOG_TRACE(...) ((void)0)
#define APP_LOG_DEBUG(...) ((void)0)
#else
#define ENGINE_LOG_TRACE(...)                                                 \
	ENGINE_LOG_AT(::engine::log::core_logger(), ::engine::log::Level::Trace, \
	              __VA_ARGS__)
#define ENGINE_LOG_DEBUG(...)                                                 \
	ENGINE_LOG_AT(::engine::log::core_logger(), ::engine::log::Level::Debug, \
	              __VA_ARGS__)
#define APP_LOG_TRACE(...)                                                    \
	ENGINE_LOG_AT(::engine::log::client_logger(), ::engine::log::Level::Trace, \
	              __VA_ARGS__)
#define APP_LOG_DEBUG(...)                                                    \
	ENGINE_LOG_AT(::engine::log::client_logger(), ::engine::log::Level::Debug, \
	              __VA_ARGS__)
#endif

#define ENGINE_LOG_INFO(...)                                                  \
	ENGINE_LOG_AT(::engine::log::core_logger(), ::engine::log::Level::Info, \
	              __VA_ARGS__)
#define ENGINE_LOG_WARN(...)                                                  \
	ENGINE_LOG_AT(::engine::log::core_logger(), ::engine::log::Level::Warn, \
	              __VA_ARGS__)
#define ENGINE_LOG_ERROR(...)                                                 \
	ENGINE_LOG_AT(::engine::log::core_logger(), ::engine::log::Level::Error, \
	              __VA_ARGS__)
#define ENGINE_LOG_CRITICAL(...)                                              \
	ENGINE_LOG_AT(::engine::log::core_logger(),                           \
	              ::engine::log::Level::Critical, __VA_ARGS__)

#define APP_LOG_INFO(...)                                                     \
	ENGINE_LOG_AT(::engine::log::client_logger(), ::engine::log::Level::Info, \
	              __VA_ARGS__)
#define APP_LOG_WARN(...)                                                     \
	ENGINE_LOG_AT(::engine::log::client_logger(), ::engine::log::Level::Warn, \
	              __VA_ARGS__)
#define APP_LOG_ERROR(...)                                                    \
	ENGINE_LOG_AT(::engine::log::client_logger(), ::engine::log::Level::Error, \
	              __VA_ARGS__)
#define APP_LOG_CRITICAL(...)                                                 \
	ENGINE_LOG_AT(::engine::log::client_logger(),                         \
	              ::engine::log::Level::Critical, __VA_ARGS__)
