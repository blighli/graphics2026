<template>
    <div class="fractal-container" ref="containerRef">
        <canvas ref="canvasRef" class="fractal-canvas" @mousedown="onMouseDown" @mousemove="onMouseMove"
            @mouseup="onMouseUp" @mouseleave="onMouseUp" @wheel.prevent="onWheel"></canvas>

        <!-- 入场加载遮罩 -->
        <transition name="fade">
            <div v-if="isLoading" class="loading-mask">
                <el-icon class="is-loading" :size="32">
                    <Loading />
                </el-icon>
                <span>正在编译分形着色器...</span>
            </div>
        </transition>

        <!-- 面板隐藏时的重新打开按钮 -->
        <transition name="fade">
            <el-button
                v-if="!panelVisible"
                class="panel-reopen-btn"
                type="primary"
                circle
                :icon="Setting"
                title="显示控制面板"
                @mousedown.stop
                @wheel.stop
                @click="panelVisible = true"
            />
        </transition>

        <!-- Element Plus 控制面板 -->
        <transition name="slide-left">
            <el-card
                v-if="panelVisible"
                class="control-panel"
                shadow="always"
                :body-style="{ padding: '16px' }"
                @mousedown.stop
                @wheel.stop
            >
                <template #header>
                    <div class="panel-header">
                        <span class="title">Mandelbrot 分形引擎</span>
                        <div class="header-right">
                            <el-tag size="small" effect="dark" type="primary">{{ fps }} FPS</el-tag>
                            <el-button
                                link
                                class="panel-hide-btn"
                                :icon="Close"
                                title="隐藏控制面板"
                                @click="panelVisible = false"
                            />
                        </div>
                    </div>
                </template>

                <!-- 预设视角切换 -->
                <div class="control-group">
                    <div class="label">预设视角过渡</div>
                    <div class="preset-group">
                        <el-button v-for="preset in presets" :key="preset.name"
                            :type="activePreset === preset.name ? 'primary' : 'default'" size="small"
                            @click="transitionToPreset(preset)">
                            {{ preset.label }}
                        </el-button>
                    </div>
                </div>

                <el-divider style="margin: 12px 0" />

                <!-- 迭代深度 -->
                <div class="control-group">
                    <div class="label-row">
                        <span>最大迭代次数</span>
                        <span class="value">{{ Math.round(uiParams.maxIter) }}</span>
                    </div>
                    <el-slider v-model="uiParams.maxIter" :min="100" :max="800" :step="10" size="small" />
                </div>

                <div class="switch-row">
                    <span>自动推进缩放</span>
                    <el-switch v-model="uiParams.autoZoom" size="small" />
                </div>

                <el-divider style="margin: 12px 0" />

                <!-- 实时坐标状态 -->
                <div class="status-info">
                    <div class="info-item">
                        <span>中心坐标:</span>
                        <code>{{ liveInfo.centerX.toFixed(6) }}, {{ liveInfo.centerY.toFixed(6) }}</code>
                    </div>
                    <div class="info-item">
                        <span>视口跨度:</span>
                        <code>{{ liveInfo.scale.toExponential(3) }}</code>
                    </div>
                </div>

                <el-button type="warning" plain size="small" style="width: 100%; margin-top: 10px" @click="resetView">
                    重置至初始全景
                </el-button>
            </el-card>
        </transition>
    </div>
</template>

<script setup>
import { ref, reactive, watch, onMounted, onBeforeUnmount } from 'vue'
import { Loading, Setting, Close } from '@element-plus/icons-vue'
import { MandelbrotRenderer } from '../fractal/MandelbrotRenderer.js'
import { FRACTAL_PRESETS, DEFAULT_TARGET_PARAMS } from '../fractal/presets.js'

const containerRef = ref(null)
const canvasRef = ref(null)

const isLoading = ref(true)
const fps = ref(60)
const activePreset = ref('overview')

// 控制面板显示/隐藏
const panelVisible = ref(true)

const presets = FRACTAL_PRESETS

// UI 双向绑定参数
const uiParams = reactive({
    maxIter: DEFAULT_TARGET_PARAMS.maxIter,
    colorShift: DEFAULT_TARGET_PARAMS.colorShift,
    glow: DEFAULT_TARGET_PARAMS.glow,
    aa: DEFAULT_TARGET_PARAMS.aa,
    autoZoom: DEFAULT_TARGET_PARAMS.autoZoom,
    autoDrift: DEFAULT_TARGET_PARAMS.autoDrift
})

// 面板展示的实时当前渲染状态
const liveInfo = reactive({
    centerX: -0.75,
    centerY: 0.0,
    scale: 1.78
})

let renderer = null
let resizeObserver = null
let isDragging = false
let lastMouseX = 0
let lastMouseY = 0
let statusTimer = null

// 监听 UI 控件变化，同步至渲染器目标参数
watch(
    () => ({ ...uiParams }),
    (val) => {
        if (renderer) {
            renderer.setTarget(val)
        }
    },
    { deep: true }
)

function transitionToPreset(preset) {
    activePreset.value = preset.name
    uiParams.autoZoom = false
    uiParams.autoDrift = false
    if (preset.maxIter) uiParams.maxIter = preset.maxIter

    renderer.setTarget({
        centerX: preset.centerX,
        centerY: preset.centerY,
        logScale: Math.log(preset.scale),
        maxIter: preset.maxIter || uiParams.maxIter,
        autoZoom: false,
        autoDrift: false
    })
}

function resetView() {
    activePreset.value = 'overview'
    Object.assign(uiParams, {
        maxIter: DEFAULT_TARGET_PARAMS.maxIter,
        colorShift: DEFAULT_TARGET_PARAMS.colorShift,
        glow: DEFAULT_TARGET_PARAMS.glow,
        aa: true,
        autoZoom: false,
        autoDrift: false
    })
    renderer.resetToOverview()
}

function onMouseDown(e) {
    isDragging = true
    lastMouseX = e.clientX
    lastMouseY = e.clientY
}

function onMouseMove(e) {
    if (!isDragging || !renderer) return
    const dx = e.clientX - lastMouseX
    const dy = e.clientY - lastMouseY
    lastMouseX = e.clientX
    lastMouseY = e.clientY

    renderer.panByPixels(dx, dy)
    activePreset.value = ''
}

function onMouseUp() {
    isDragging = false
}

function onWheel(e) {
    if (!renderer) return
    const factor = e.deltaY > 0 ? 1.12 : 0.89
    renderer.zoomByFactor(factor)
    activePreset.value = ''
}

onMounted(() => {
    try {
        renderer = new MandelbrotRenderer(canvasRef.value)
        renderer.init()
        isLoading.value = false

        renderer.start((newFps) => {
            fps.value = newFps
        })

        statusTimer = setInterval(() => {
            if (renderer) {
                const cur = renderer.getCurrentParams()
                liveInfo.centerX = cur.centerX
                liveInfo.centerY = cur.centerY
                liveInfo.scale = cur.scale
            }
        }, 80)

        resizeObserver = new ResizeObserver(() => {
            renderer?.resize()
        })
        resizeObserver.observe(containerRef.value)
    } catch (err) {
        console.error(err)
    }
})

onBeforeUnmount(() => {
    if (statusTimer) clearInterval(statusTimer)
    resizeObserver?.disconnect()
    renderer?.destroy()
    renderer = null
})
</script>

<style scoped>
.fractal-container {
    position: relative;
    width: 100vw;
    height: 100vh;
    overflow: hidden;
    background-color: #000624;
    user-select: none;
}

.fractal-canvas {
    display: block;
    width: 100%;
    height: 100%;
    cursor: grab;
}

.fractal-canvas:active {
    cursor: grabbing;
}

.loading-mask {
    position: absolute;
    inset: 0;
    background: #000624;
    color: #40c4ff;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 12px;
    z-index: 20;
    font-size: 14px;
}

/* 面板隐藏后的重新打开按钮 */
.panel-reopen-btn {
    position: absolute;
    top: 20px;
    right: 20px;
    z-index: 10;
    background: rgba(6, 18, 52, 0.82) !important;
    border: 1px solid rgba(64, 196, 255, 0.45) !important;
    color: #7ee0ff !important;
    backdrop-filter: blur(12px);
}

.panel-reopen-btn:hover {
    background: rgba(20, 60, 130, 0.9) !important;
    border-color: #66d9ff !important;
    color: #ffffff !important;
}

.control-panel {
    position: absolute;
    top: 20px;
    right: 20px;
    width: 310px;
    z-index: 10;
    background: rgba(6, 18, 52, 0.78) !important;
    backdrop-filter: blur(12px);
    border: 1px solid rgba(64, 196, 255, 0.28) !important;
    color: #e2f1ff;
}

:deep(.el-card__header) {
    border-bottom: 1px solid rgba(64, 196, 255, 0.18);
    padding: 12px 16px;
}

.panel-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
}

.header-right {
    display: flex;
    align-items: center;
    gap: 8px;
}

.title {
    font-weight: 600;
    font-size: 14px;
    color: #7ee0ff;
}

.panel-hide-btn {
    color: #8ab4dc !important;
    font-size: 16px;
    padding: 0;
    height: auto;
}

.panel-hide-btn:hover {
    color: #66d9ff !important;
}

.control-group {
    margin-bottom: 10px;
}

.label,
.label-row {
    font-size: 12px;
    color: #a8c8e8;
    margin-bottom: 6px;
}

.label-row {
    display: flex;
    justify-content: space-between;
}

.value {
    color: #4dd0ff;
    font-family: monospace;
}

.preset-group {
    display: flex;
    flex-wrap: wrap;
    gap: 6px;
}

.preset-group :deep(.el-button) {
    margin-left: 0 !important;
    flex: 1 1 30%;
    font-size: 12px;
}

.switch-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    font-size: 12px;
    color: #a8c8e8;
    margin: 8px 0;
}

.status-info {
    background: rgba(0, 0, 0, 0.35);
    border-radius: 6px;
    padding: 8px 10px;
    font-size: 12px;
}

.info-item {
    display: flex;
    justify-content: space-between;
    margin-bottom: 4px;
    color: #8ab4dc;
}

.info-item:last-child {
    margin-bottom: 0;
}

.info-item code {
    color: #66d9ff;
    font-family: monospace;
}

.fade-enter-active,
.fade-leave-active {
    transition: opacity 0.35s ease;
}

.fade-enter-from,
.fade-leave-to {
    opacity: 0;
}

.slide-left-enter-active,
.slide-left-leave-active {
    transition: all 0.4s cubic-bezier(0.22, 1, 0.36, 1);
}

.slide-left-enter-from,
.slide-left-leave-to {
    opacity: 0;
    transform: translateX(30px);
}
</style>