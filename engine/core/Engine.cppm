export module Engine;
import std;

export namespace engine
{
class Application
{
public:
	void log(const std::string &message);
	void run();
};
} // namespace engine
