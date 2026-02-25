#include <cstdio>

#include <RmlUi/Core.h>
#include <RmlUi/Debugger.h>

#include <rmlui_backend.hpp>

#include <curl/curl.h>

static bool process_key_down_shortcuts(Rml::Context* context, Rml::Input::KeyIdentifier key, int keyModifier, float nativeDpRatio, bool priority);

// Eventually we need to replace this with a proper handler - curl has an async request handling API
static void test_run_curl() {
	curl_global_init(CURL_GLOBAL_ALL);

	CURL* curl = curl_easy_init();

	if (!curl) {
		curl_global_cleanup();
		return;
	}

	curl_easy_setopt(curl, CURLOPT_URL, "http://google.com");

	auto writefn = [](void* ptr, size_t size, size_t nmemb, std::string* data) -> size_t {
		data->append((const char*)ptr, size * nmemb);
		return size * nmemb;
	};

	std::string response;
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, +writefn);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

	CURLcode res = curl_easy_perform(curl);
	if (res != CURLE_OK) {
		printf("Failed curl HTTP GET %s\n", curl_easy_strerror(res));
	}
	else {
		printf("CURL: %s\n", response.c_str());
	}

	curl_easy_cleanup(curl);
	curl_global_cleanup();
}

class MyEventListener final : public Rml::EventListener {
	public:
		void ProcessEvent(Rml::Event& event) override {
			if (auto v = event.GetCurrentElement()->GetAttribute("value")) {
				for (auto& [k, val] : event.GetParameters()) {
					printf("param: %s = %c\n", k.c_str(), (int)val.GetType());
				}
				puts(v->Get<Rml::String>().c_str());
			}
		}
};

int main() {
	//test_run_curl();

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
		//doc->GetElementById("testinput")->AddEventListener(Rml::EventId::Change, &listener, true);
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