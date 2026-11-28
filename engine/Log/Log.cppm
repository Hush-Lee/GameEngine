export module Engine.Logging;
import std;

export namespace engine::log {
enum class Level : std::uint8_t { Trace, Debug, Info, Warn, Error, Critical };

std::string_view to_string(Level level); // "TRACE" / "INFO" ...

// 宏在调用点用 __FILE__/__LINE__/__func__ 构造，避免宏头文件依赖 <source_location>。
struct SourceLocation {
	const char *file;
	int line;
	const char *function;
};

class Logger {
      public:
	explicit Logger(std::string name, Level level = Level::Info);
	Logger(const Logger &) = delete;
	Logger &operator=(const Logger &) = delete;

	void set_level(Level level);
	[[nodiscard]] bool should_log(Level level) const;

	template <typename... Args>
	void log(Level level, const SourceLocation &loc, std::format_string<Args...> fmt,
	         Args &&...args)
	{
		if (!should_log(level))
			return;
		write(level, std::format(fmt, std::forward<Args>(args)...), loc);
	}

      private:
	void write(Level level, std::string_view msg,
	           const SourceLocation &loc); // 真正格式化+输出
	std::string name_;
	std::atomic<Level> level_;
	std::mutex mutex_;
};

Logger &core_logger();   // Meyers 单例，名字 "ENGINE"
Logger &client_logger(); // Meyers 单例，名字 "APP"
} // namespace engine::log
