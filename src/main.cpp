#include <cstdio>

#include <RmlUi/Core.h>
#include <RmlUi/Debugger.h>

#include <rmlui_backend.hpp>

#include <curl/curl.h>

#include <memory>
#include <string_view>

#include <simdjson.h>

static size_t http_writer(void* ptr, size_t size, size_t nmemb, std::string* result) {
	result->append(reinterpret_cast<const char*>(ptr), size * nmemb);
	return size * nmemb;
}

static size_t http_post_reader(char* dest, size_t size, size_t nmemb, std::string_view* str) {
	auto bufferSize = size * nmemb;

	if (!str->empty()) {
		auto copySize = str->size() > bufferSize ? bufferSize : str->size();
		std::memcpy(dest, str->data(), copySize);

		*str = str->substr(copySize);

		return copySize;
	}

	return 0;
}

namespace MD {

struct CurlEasyDeletor {
	void operator()(CURL* curl) {
		curl_easy_cleanup(curl);
	}
};

class CurlRequest {
	public:
		explicit CurlRequest(const char* url)
				: m_curl(curl_easy_init()) {
			curl_easy_setopt(m_curl.get(), CURLOPT_URL, url);
			curl_easy_setopt(m_curl.get(), CURLOPT_WRITEFUNCTION, http_writer);
			curl_easy_setopt(m_curl.get(), CURLOPT_WRITEDATA, &m_response);
		}

		CurlRequest(const CurlRequest&) = delete;
		void operator=(const CurlRequest&) = delete;

		CurlRequest(CurlRequest&&) = delete;
		void operator=(CurlRequest&&) = delete;

		CURLcode http_get() {
			return curl_easy_perform(m_curl.get());
		}

		CURLcode http_post(std::string_view str) {
			curl_easy_setopt(m_curl.get(), CURLOPT_POST, 1);
			curl_easy_setopt(m_curl.get(), CURLOPT_READFUNCTION, http_post_reader);
			curl_easy_setopt(m_curl.get(), CURLOPT_READDATA, &str);

			return curl_easy_perform(m_curl.get());
		}

		long response_code() {
			long code{};
			curl_easy_getinfo(m_curl.get(), CURLINFO_RESPONSE_CODE, &code);
			return code;
		}

		const std::string& response() const {
			return m_response;
		}
	private:
		std::unique_ptr<CURL, CurlEasyDeletor> m_curl;
		std::string m_response;
};

struct LoginState {
	std::string userID;
	std::string accessToken;
	std::string homeServer;
	std::string deviceID;
};

LoginState g_loginState;

}

static bool process_key_down_shortcuts(Rml::Context* context, Rml::Input::KeyIdentifier key, int keyModifier, float nativeDpRatio, bool priority);

class MyEventListener final : public Rml::EventListener {
	public:
		void ProcessEvent(Rml::Event& event) override {
			auto& id = event.GetCurrentElement()->GetId();

			if (id.compare("login") == 0) {
				simdjson::builder::string_builder builder;
				builder.start_object();

				builder.append_key_value("type", "m.login.password");
				builder.append_comma();

				builder.escape_and_append_with_quotes("identifier");
				builder.append_colon();
				builder.start_object();
				builder.append_key_value("type", "m.id.user");
				builder.append_comma();
				builder.append_key_value("user", event.GetParameter<Rml::String>("username", "").c_str());
				builder.end_object();
				builder.append_comma();

				builder.append_key_value("password", event.GetParameter<Rml::String>("password", "").c_str());

				builder.end_object();

				if (std::string_view sv; builder.view().get(sv) == 0) {
					auto reqUrl = std::string("https://") + event.GetParameter<Rml::String>("server", "")
						+ "/_matrix/client/v3/login";
					MD::CurlRequest req(reqUrl.c_str());

					if (auto res = req.http_post(sv); res == CURLE_OK) {
						auto code = req.response_code();

						if (code == 200) {
							printf("Raw result: %s\n", req.response().c_str());
							simdjson::ondemand::parser parser;
							simdjson::padded_string paddedStr(req.response());
							auto doc = parser.iterate(paddedStr);

							// FIXME: Come up with a way to make the entire operation fail if missing a key
							if (std::string_view userID; doc["user_id"].get(userID) == 0) {
								MD::g_loginState.userID = userID;
							}

							if (std::string_view token; doc["access_token"].get(token) == 0) {
								MD::g_loginState.accessToken = token;
							}
							else {
								puts("Failed to get access token");
							}

							if (std::string_view homeServer; doc["home_server"].get(homeServer) == 0) {
								MD::g_loginState.homeServer = homeServer;
							}

							if (std::string_view deviceID; doc["device_id"].get(deviceID) == 0) {
								MD::g_loginState.deviceID = deviceID;
							}

							auto* rmlDoc = event.GetCurrentElement()->GetOwnerDocument();
							auto* elemLoginStatus = rmlDoc->GetElementById("loginstatus");

							if (elemLoginStatus) {
								Rml::String msg = "Logged in as ";
								msg.append(MD::g_loginState.userID);
								msg.append("<br />Device ID: ");
								msg.append(MD::g_loginState.deviceID);
								msg.append("<br />Access Token: ");
								msg.append(MD::g_loginState.accessToken);

								elemLoginStatus->SetInnerRML(msg);
							}
						}
						else {
							printf("Login error: (%ld) %s\n", code, req.response().c_str());
						}
					}
					else {
						printf("Failed login POST %s\n", curl_easy_strerror(res));
					}
				}
			}
		}
};

int main() {
	if (!Backend::Initialize("MD Chat", 1200, 800, true)) {
		return 1;
	}

	Rml::SetSystemInterface(Backend::GetSystemInterface());
	Rml::SetRenderInterface(Backend::GetRenderInterface());

	Rml::Initialise();

	auto* context = Rml::CreateContext("main", Rml::Vector2i(1200, 800));

	if (!context) {
		Rml::Shutdown();
		Backend::Shutdown();
	}

	Rml::Debugger::Initialise(context);

	MyEventListener listener;
	if (auto* doc = context->LoadDocument("../test.rml")) {
		doc->GetElementById("login")->AddEventListener(Rml::EventId::Submit, &listener, false);
		doc->Show();

		puts("Successfully loaded document");
	}

	bool running = true;

	while (running) {
		running = Backend::ProcessEvents(context, process_key_down_shortcuts, true);

		context->Update();

		Backend::BeginFrame();
		context->Render();
		Backend::PresentFrame();
	}

	Rml::Shutdown();
	Backend::Shutdown();
}

static bool process_key_down_shortcuts(Rml::Context* context, Rml::Input::KeyIdentifier key, int keyModifier, float nativeDpRatio, bool priority) {
	// Result should return true to allow the event to propagate to the next handler.
	if (!context) {
		return true;
	}

	bool result = false;

	// From RmlUi:
	// This function is intended to be called twice by the backend, before and after submitting the key event to the context. This way we can
	// intercept shortcuts that should take priority over the context, and then handle any shortcuts of lower priority if the context did not
	// intercept it.
	if (priority) {
		if (key == Rml::Input::KI_F8) {
			Rml::Debugger::SetVisible(!Rml::Debugger::IsVisible());
		}
		else {
			// Propagate the key down event to the context.
			result = true;
		}
	}
	// We arrive here when no priority keys are detected and the key was not consumed by the context. Check for shortcuts of lower priority.
	else {
		// Propagate the key down event to the context.
		result = true;
	}

	return result;
}
