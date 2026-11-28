module Engine.Logging;
import std;

namespace engine::log
{
std::string_view to_string(Level level)
{
	switch (level) {
	case Level::Trace:
		return "TRACE";
	case Level::Debug:
		return "DEBUG";
	case Level::Info:
		return "INFO";
	case Level::Warn:
		return "WARN";
	case Level::Error:
		return "ERROR";
	case Level::Critical:
		return "CRITICAL";
	}
	return "UNKNOWN";
}

Logger::Logger(std::string name, Level level)
    : name_(std::move(name)), level_(level)
{
}

void Logger::set_level(Level level)
{
	level_.store(level, std::memory_order_relaxed);
}

bool Logger::should_log(Level level) const
{
	return level >= level_.load(std::memory_order_relaxed);
}

void Logger::write(Level level, std::string_view msg,
                   const SourceLocation &loc)
{
	std::lock_guard lock(mutex_);
	std::println(std::cerr, "[{}] {} {}:{} ({}): {}", name_, to_string(level),
	             loc.file, loc.line, loc.function, msg);
}

Logger &core_logger()
{
	static Logger logger{"ENGINE"};
	return logger;
}

Logger &client_logger()
{
	static Logger logger{"APP"};
	return logger;
}
} // namespace engine::log
