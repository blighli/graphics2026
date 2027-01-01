import vertexShaderSource from './shaders/vertex.glsl?raw'
import fragmentShaderSource from './shaders/fragment.glsl?raw'
import { DEFAULT_TARGET_PARAMS } from './presets.js'

export class MandelbrotRenderer {
    constructor(canvas) {
        this.canvas = canvas
        this.gl = null
        this.program = null
        this.uniforms = {}
        this.rafId = null
        this.lastTime = 0

        // FPS 统计
        this.frameCount = 0
        this.fpsAccumulator = 0
        this.onFpsUpdate = null

        // 目标参数（UI 控制或外部设置）
        this.target = { ...DEFAULT_TARGET_PARAMS }

        // 当前实际渲染参数（通过阻尼插值逼近 target）
        this.current = {
            centerX: -0.65, // 入场初始略偏，自动产生平滑推进过渡
            centerY: 0.02,
            logScale: Math.log(2.3),
            scale: 2.3,
            maxIter: DEFAULT_TARGET_PARAMS.maxIter,
            colorShift: DEFAULT_TARGET_PARAMS.colorShift,
            glow: DEFAULT_TARGET_PARAMS.glow,
            aa: 1.0
        }
    }

    // 编译单个着色器
    _compileShader(type, source) {
        const gl = this.gl
        const shader = gl.createShader(type)
        gl.shaderSource(shader, source)
        gl.compileShader(shader)
        if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
            const info = gl.getShaderInfoLog(shader)
            gl.deleteShader(shader)
            throw new Error(`Shader compile error: ${info}`)
        }
        return shader
    }

    // 初始化 WebGL
    init() {
        const gl = this.canvas.getContext('webgl', {
            antialias: false,
            depth: false,
            stencil: false,
            powerPreference: 'high-performance'
        })
        if (!gl) {
            throw new Error('当前浏览器不支持 WebGL')
        }
        this.gl = gl

        const vs = this._compileShader(gl.VERTEX_SHADER, vertexShaderSource)
        const fs = this._compileShader(gl.FRAGMENT_SHADER, fragmentShaderSource)

        this.program = gl.createProgram()
        gl.attachShader(this.program, vs)
        gl.attachShader(this.program, fs)
        gl.linkProgram(this.program)

        if (!gl.getProgramParameter(this.program, gl.LINK_STATUS)) {
            throw new Error(`Program link error: ${gl.getProgramInfoLog(this.program)}`)
        }

        gl.useProgram(this.program)

        // 全屏四边形顶点缓冲
        const vertices = new Float32Array([
            -1, -1, 1, -1, -1, 1,
            -1, 1, 1, -1, 1, 1
        ])
        const buffer = gl.createBuffer()
        gl.bindBuffer(gl.ARRAY_BUFFER, buffer)
        gl.bufferData(gl.ARRAY_BUFFER, vertices, gl.STATIC_DRAW)

        const posLoc = gl.getAttribLocation(this.program, 'a_position')
        gl.enableVertexAttribArray(posLoc)
        gl.vertexAttribPointer(posLoc, 2, gl.FLOAT, false, 0, 0)

        // 缓存 Uniform 地址
        this.uniforms = {
            resolution: gl.getUniformLocation(this.program, 'u_resolution'),
            center: gl.getUniformLocation(this.program, 'u_center'),
            scale: gl.getUniformLocation(this.program, 'u_scale'),
            time: gl.getUniformLocation(this.program, 'u_time'),
            maxIter: gl.getUniformLocation(this.program, 'u_maxIter'),
            colorShift: gl.getUniformLocation(this.program, 'u_colorShift'),
            glow: gl.getUniformLocation(this.program, 'u_glow'),
            aa: gl.getUniformLocation(this.program, 'u_aa')
        }

        this.resize()
    }

    // 自适应 DPR 调整画布尺寸
    resize() {
        if (!this.gl) return
        const dpr = Math.min(window.devicePixelRatio || 1, 2)
        const width = Math.floor(this.canvas.clientWidth * dpr)
        const height = Math.floor(this.canvas.clientHeight * dpr)

        if (this.canvas.width !== width || this.canvas.height !== height) {
            this.canvas.width = width
            this.canvas.height = height
            this.gl.viewport(0, 0, width, height)
        }
    }

    // 更新目标参数（支持局部更新）
    setTarget(partialParams) {
        Object.assign(this.target, partialParams)
    }

    // 获取当前平滑后参数（供 UI 显示）
    getCurrentParams() {
        return { ...this.current }
    }

    // 交互平移（自动转换为当前尺度下的世界坐标增量）
    panByPixels(dx, dy) {
        const scaleFactor = this.current.scale / this.canvas.clientHeight
        this.target.centerX -= dx * scaleFactor
        this.target.centerY += dy * scaleFactor
    }

    // 交互滚轮缩放
    zoomByFactor(factor) {
        this.target.autoZoom = false
        this.target.logScale += Math.log(factor)
        // 限制极值范围
        this.target.logScale = Math.max(
            Math.log(0.0002),
            Math.min(Math.log(8.0), this.target.logScale)
        )
    }

    // 重置到全景过渡
    resetToOverview() {
        Object.assign(this.target, {
            centerX: -0.75,
            centerY: 0.0,
            logScale: Math.log(1.78),
            maxIter: 350,
            colorShift: 0.0,
            glow: 1.15,
            aa: true,
            autoZoom: false,
            autoDrift: false
        })
    }

    // 启动渲染循环
    start(onFpsUpdate) {
        this.onFpsUpdate = onFpsUpdate
        this.lastTime = performance.now()
        this._loop(this.lastTime)
    }

    // 停止渲染
    stop() {
        if (this.rafId) {
            cancelAnimationFrame(this.rafId)
            this.rafId = null
        }
    }

    // 销毁资源
    destroy() {
        this.stop()
        if (this.gl && this.program) {
            this.gl.deleteProgram(this.program)
        }
        this.gl = null
    }

    // 主循环
    _loop(now) {
        const dt = Math.min((now - this.lastTime) / 1000, 0.1)
        this.lastTime = now

        // FPS 计算
        this.frameCount++
        this.fpsAccumulator += dt
        if (this.fpsAccumulator >= 0.5) {
            const fps = Math.round(this.frameCount / this.fpsAccumulator)
            if (this.onFpsUpdate) this.onFpsUpdate(fps)
            this.frameCount = 0
            this.fpsAccumulator = 0
        }

        // 自动深海缩放推进
        if (this.target.autoZoom) {
            this.target.logScale -= dt * 0.18
            if (this.target.logScale < Math.log(0.003)) {
                this.target.logScale = Math.log(1.78)
                this.target.centerX = -0.75
                this.target.centerY = 0.0
            }
        }

        // 呼吸动态色相漂移
        if (this.target.autoDrift) {
            this.target.colorShift = Math.sin(now * 0.001) * 25.0
        }

        // 指数平滑阻尼插值（帧率无关）
        const k = 1.0 - Math.exp(-dt * 5.5)
        const cur = this.current
        const tgt = this.target

        cur.centerX += (tgt.centerX - cur.centerX) * k
        cur.centerY += (tgt.centerY - cur.centerY) * k
        cur.logScale += (tgt.logScale - cur.logScale) * k
        cur.scale = Math.exp(cur.logScale)
        cur.maxIter += (tgt.maxIter - cur.maxIter) * k
        cur.colorShift += (tgt.colorShift - cur.colorShift) * k
        cur.glow += (tgt.glow - cur.glow) * k
        cur.aa += ((tgt.aa ? 1.0 : 0.0) - cur.aa) * k

        // 绘制
        const gl = this.gl
        if (gl && this.program) {
            gl.uniform2f(this.uniforms.resolution, this.canvas.width, this.canvas.height)
            gl.uniform2f(this.uniforms.center, cur.centerX, cur.centerY)
            gl.uniform1f(this.uniforms.scale, cur.scale)
            gl.uniform1f(this.uniforms.time, now * 0.001)
            gl.uniform1f(this.uniforms.maxIter, cur.maxIter)
            gl.uniform1f(this.uniforms.colorShift, cur.colorShift)
            gl.uniform1f(this.uniforms.glow, cur.glow)
            gl.uniform1f(this.uniforms.aa, cur.aa)

            gl.drawArrays(gl.TRIANGLES, 0, 6)
        }

        this.rafId = requestAnimationFrame((t) => this._loop(t))
    }
}