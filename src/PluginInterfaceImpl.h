#pragma once

#include <atomic>

#include "PluginAPI.h"

#include <atomic>

namespace hdt
{
	class PluginInterfaceImpl final : public PluginInterface
	{
	public:
		PluginInterfaceImpl() = default;
		~PluginInterfaceImpl() = default;

		PluginInterfaceImpl(const PluginInterfaceImpl&) = delete;
		PluginInterfaceImpl& operator=(const PluginInterfaceImpl&) = delete;

		virtual const VersionInfo& getVersionInfo() const { return m_versionInfo; }

		virtual void addListener(IPreStepListener* l) override;
		virtual void removeListener(IPreStepListener* l) override;

		virtual void addListener(IPostStepListener* l) override;
		virtual void removeListener(IPostStepListener* l) override;

		virtual void addPreSkinningListener(IPreSkinningListener* l) override;
		virtual void removePreSkinningListener(IPreSkinningListener* l) override;
		virtual void addPostSkinningListener(IPostSkinningListener* l) override;
		virtual void removePostSkinningListener(IPostSkinningListener* l) override;

		void onPostPostLoad();

		void onPreStep(const PreStepEvent& e) { m_preStepDispatcher.SendEvent(std::addressof(e)); }
		void onPostStep(const PostStepEvent& e) { m_postStepDispatcher.SendEvent(std::addressof(e)); }
		// Lets the skinning hot path skip building and dispatching PreSkinningEvent when nobody listens.
		bool hasPreSkinningListeners() const noexcept { return m_preSkinningListenerCount.load(std::memory_order_acquire) != 0; }
		void onPreSkinning(const PreSkinningEvent& e) {
			if (hasPreSkinningListeners()) {
				m_preSkinningDispatcher.SendEvent(std::addressof(e));
			}
		}
		bool hasPostSkinningListeners() const noexcept { return m_postSkinningListenerCount.load(std::memory_order_acquire) != 0; }
		void onPostSkinning(const PostSkinningEvent& e) {
			if (hasPostSkinningListeners()) {
				m_postSkinningDispatcher.SendEvent(std::addressof(e));
			}
		}

		void init(const SKSE::LoadInterface* skse);

	private:
		VersionInfo m_versionInfo{ INTERFACE_VERSION, BULLET_VERSION };
		RE::BSTEventSource<PreStepEvent> m_preStepDispatcher;
		RE::BSTEventSource<PostStepEvent> m_postStepDispatcher;
		RE::BSTEventSource<PreSkinningEvent> m_preSkinningDispatcher;
		std::atomic_size_t m_preSkinningListenerCount{ 0 };
		RE::BSTEventSource<PostSkinningEvent> m_postSkinningDispatcher;
		std::atomic_size_t m_postSkinningListenerCount{ 0 };

		SKSE::PluginHandle m_sksePluginHandle;
		SKSE::MessagingInterface* m_skseMessagingInterface;
	};

	extern PluginInterfaceImpl g_pluginInterface;
}
