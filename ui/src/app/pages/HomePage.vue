<script setup lang="ts">
import { useQuery } from "@tanstack/vue-query"
import { MonitorSmartphone } from "@lucide/vue"
import { computed } from "vue"
import { useI18n } from "vue-i18n"
import { useRouter } from "vue-router"

import { Alert, AlertDescription } from "@/components/ui/alert"
import { ItemGroup } from "@/components/ui/item"
import SectionCard from "@/core/components/SectionCard.vue"
import { bridge } from "@/core/bridge"
import { featureManifest } from "@/core/duckd"
import type { FeatureDefinition } from "@/core/features"
import { availability, contributions, features } from "@/core/features"

import FeatureItem from "../components/FeatureItem.vue"

const { t } = useI18n()
const router = useRouter()
const hostAvailable = bridge().available

const manifest = useQuery({
  queryKey: ["features"],
  queryFn: featureManifest,
  enabled: hostAvailable,
  staleTime: Number.POSITIVE_INFINITY,
})

const widgets = contributions("homeWidgets")
const groups = computed(() =>
  (["tool", "system"] as const)
    .map((placement) => ({
      placement,
      items: features().filter((feature) => (feature.placement ?? "tool") === placement),
    }))
    .filter((group) => group.items.length > 0),
)

function state(feature: FeatureDefinition) {
  return hostAvailable ? availability(feature, manifest.data.value) : "available"
}
</script>

<template>
  <div class="flex flex-col gap-6 p-4">
    <Alert v-if="!hostAvailable">
      <MonitorSmartphone />
      <AlertDescription>{{ t("core.home.noHost") }}</AlertDescription>
    </Alert>

    <component :is="widget" v-for="(widget, index) in widgets" :key="index" />

    <SectionCard
      v-for="group in groups"
      :key="group.placement"
      :title="group.placement === 'tool' ? t('core.home.tools') : t('core.home.system')"
      plain
    >
      <ItemGroup>
        <FeatureItem
          v-for="feature in group.items"
          :key="feature.id"
          :feature="feature"
          :availability="state(feature)"
          @open="(feature: FeatureDefinition) => router.push(`/${feature.id}`)"
        />
      </ItemGroup>
    </SectionCard>
  </div>
</template>
