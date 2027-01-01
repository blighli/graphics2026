import vertexShaderSource from './shaders/vertex.glsl?raw'
import fragmentShaderSource from './shaders/fragment.glsl?raw'
import { DEFAULT_TARGET_PARAMS } from './presets.js'

const BLIT_FRAGMENT_SOURCE = `#version 300 es
precision highp float;

uniform sampler2D u_tex;
uniform vec2 u_resolution;

out vec4 fragColor;

void main() {
  vec2 uv = gl_FragCoord.xy / u_resolution;
  fragColor = vec4(texture(u_tex, uv).rgb, 1.0);
}
`

// 把 double 拆成两个 float，尽量保留高倍缩放下的中心坐标精度
function splitFloat(v) {
  const hi = Math.fround(v)
  const lo = Math.fround(v - hi)
  return [hi, lo]
}

// 低差异序列，用于静止时的亚像素抖动累积
function lowDiscrepancyJitter(n) {
  const x = ((n * 0.7548776662466927) % 1.0) - 0.5
  const y = ((n * 0.5698402909980532) % 1.0) - 0.5
  return [x, y]
}

export class MandelbrotRenderer {
  constructor(canvas) {
    this.canvas = canvas
    this.gl = null

    this.mainProgram = null
    this.blitProgram = null
    this.mainUniforms = {}
    this.blitUniforms = {}

    this.vertexBuffer = null
    this.mainPosLoc = -1
    this.blitPosLoc = -1

    // 双 FBO 乒乓累积
    this.fbos = []
    this.textures = []
    this.fboIndex = 0
    this.fboWidth = 0
    this.fboHeight = 0

    // 静止后最多累积 24 帧
    this.maxSamples = 24
    this.sampleCount = 0

    this.rafId = null
    this.lastTime = 0

    this.frameCount = 0
    this.fpsAccumulator = 0
    this.onFpsUpdate = null

    this.target = { ...DEFAULT_TARGET_PARAMS }

    this.current = {
      centerX: -0.65,
      centerY: 0.02,
      logScale: Math.log(2.3),
      scale: 2.3,
      maxIter: DEFAULT_TARGET_PARAMS.maxIter,
      colorShift: DEFAULT_TARGET_PARAMS.colorShift,
      glow: DEFAULT_TARGET_PARAMS.glow,
      aa: 1.0
    }

    this._lastSig = null
  }

  _compileShader(type, source) {
    const gl = this.gl
    const shader = gl.createShader(type)
    gl.shaderSource(shader, source)
    gl.compileShader(shader)

    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
      const info = gl.getShaderInfoLog(shader)
      gl.deleteShader(shader)
      throw new Error(`Shader compile error:\n${info}`)
    }
    return shader
  }

  _createProgram(vsSource, fsSource) {
    const gl = this.gl
    const vs = this._compileShader(gl.VERTEX_SHADER, vsSource)
    const fs = this._compileShader(gl.FRAGMENT_SHADER, fsSource)

    const program = gl.createProgram()
    gl.attachShader(program, vs)
    gl.attachShader(program, fs)
    gl.linkProgram(program)

    gl.deleteShader(vs)
    gl.deleteShader(fs)

    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
      const info = gl.getProgramInfoLog(program)
      gl.deleteProgram(program)
      throw new Error(`Program link error:\n${info}`)
    }

    return program
  }

  init() {
    const gl = this.canvas.getContext('webgl2', {
      antialias: false,
      depth: false,
      stencil: false,
      alpha: false,
      powerPreference: 'high-performance'
    })

    if (!gl) {
      throw new Error('当前浏览器不支持 WebGL2，请使用新版 Chrome/Edge/Firefox')
    }

    this.gl = gl

    this.mainProgram = this._createProgram(vertexShaderSource, fragmentShaderSource)
    this.blitProgram = this._createProgram(vertexShaderSource, BLIT_FRAGMENT_SOURCE)

    // 主着色器 uniforms
    this.mainUniforms = {
      resolution: gl.getUniformLocation(this.mainProgram, 'u_resolution'),
      centerHi: gl.getUniformLocation(this.mainProgram, 'u_centerHi'),
      centerLo: gl.getUniformLocation(this.mainProgram, 'u_centerLo'),
      scale: gl.getUniformLocation(this.mainProgram, 'u_scale'),
      time: gl.getUniformLocation(this.mainProgram, 'u_time'),
      maxIter: gl.getUniformLocation(this.mainProgram, 'u_maxIter'),
      colorShift: gl.getUniformLocation(this.mainProgram, 'u_colorShift'),
      glow: gl.getUniformLocation(this.mainProgram, 'u_glow'),
      jitter: gl.getUniformLocation(this.mainProgram, 'u_jitter'),
      prevFrame: gl.getUniformLocation(this.mainProgram, 'u_prevFrame'),
      blend: gl.getUniformLocation(this.mainProgram, 'u_blend')
    }

    // Blit 着色器 uniforms
    this.blitUniforms = {
      tex: gl.getUniformLocation(this.blitProgram, 'u_tex'),
      resolution: gl.getUniformLocation(this.blitProgram, 'u_resolution')
    }

    this.mainPosLoc = gl.getAttribLocation(this.mainProgram, 'a_position')
    this.blitPosLoc = gl.getAttribLocation(this.blitProgram, 'a_position')

    // 全屏四边形
    const vertices = new Float32Array([
      -1, -1,
       1, -1,
      -1,  1,
      -1,  1,
       1, -1,
       1,  1
    ])

    this.vertexBuffer = gl.createBuffer()
    gl.bindBuffer(gl.ARRAY_BUFFER, this.vertexBuffer)
    gl.bufferData(gl.ARRAY_BUFFER, vertices, gl.STATIC_DRAW)

    gl.disable(gl.DEPTH_TEST)
    gl.disable(gl.BLEND)

    this.resize()
  }

  _createFBOs(width, height) {
    const gl = this.gl

    // 清理旧的
    for (let i = 0; i < this.fbos.length; i++) {
      gl.deleteFramebuffer(this.fbos[i])
      gl.deleteTexture(this.textures[i])
    }
    this.fbos = []
    this.textures = []

    for (let i = 0; i < 2; i++) {
      const tex = gl.createTexture()
      gl.bindTexture(gl.TEXTURE_2D, tex)
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST)
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST)
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE)
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE)

      gl.texImage2D(
        gl.TEXTURE_2D,
        0,
        gl.RGBA8,
        width,
        height,
        0,
        gl.RGBA,
        gl.UNSIGNED_BYTE,
        null
      )

      const fbo = gl.createFramebuffer()
      gl.bindFramebuffer(gl.FRAMEBUFFER, fbo)
      gl.framebufferTexture2D(
        gl.FRAMEBUFFER,
        gl.COLOR_ATTACHMENT0,
        gl.TEXTURE_2D,
        tex,
        0
      )

      const status = gl.checkFramebufferStatus(gl.FRAMEBUFFER)
      if (status !== gl.FRAMEBUFFER_COMPLETE) {
        console.warn('FBO incomplete:', status)
      }

      this.fbos.push(fbo)
      this.textures.push(tex)
    }

    gl.bindFramebuffer(gl.FRAMEBUFFER, null)

    this.fboWidth = width
    this.fboHeight = height
    this.fboIndex = 0
    this.sampleCount = 0
    this._lastSig = null
  }

  resize() {
    if (!this.gl) return

    // 高分辨率渲染，减少放大后的发糊
    const dpr = Math.min((window.devicePixelRatio || 1) * 1.5, 2.5)
    const width = Math.max(1, Math.floor(this.canvas.clientWidth * dpr))
    const height = Math.max(1, Math.floor(this.canvas.clientHeight * dpr))

    if (this.fboWidth !== width || this.fboHeight !== height) {
      this.canvas.width = width
      this.canvas.height = height
      this._createFBOs(width, height)
    }
  }

  setTarget(partial) {
    Object.assign(this.target, partial)
    this.sampleCount = 0
    this._lastSig = null
  }

  getCurrentParams() {
    return { ...this.current }
  }

  panByPixels(dx, dy) {
    const scaleFactor = this.current.scale / this.canvas.clientHeight
    this.target.centerX -= dx * scaleFactor
    this.target.centerY += dy * scaleFactor
    this.sampleCount = 0
    this._lastSig = null
  }

  zoomByFactor(factor) {
    this.target.autoZoom = false
    this.target.logScale += Math.log(factor)
    this.target.logScale = Math.max(
      Math.log(0.00005),
      Math.min(Math.log(8.0), this.target.logScale)
    )
    this.sampleCount = 0
    this._lastSig = null
  }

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
    this.sampleCount = 0
    this._lastSig = null
  }

  start(onFpsUpdate) {
    this.onFpsUpdate = onFpsUpdate
    this.lastTime = performance.now()
    this._loop(this.lastTime)
  }

  stop() {
    if (this.rafId) {
      cancelAnimationFrame(this.rafId)
      this.rafId = null
    }
  }

  destroy() {
    this.stop()
    const gl = this.gl
    if (gl) {
      if (this.mainProgram) gl.deleteProgram(this.mainProgram)
      if (this.blitProgram) gl.deleteProgram(this.blitProgram)
      if (this.vertexBuffer) gl.deleteBuffer(this.vertexBuffer)

      for (let i = 0; i < this.fbos.length; i++) {
        gl.deleteFramebuffer(this.fbos[i])
        gl.deleteTexture(this.textures[i])
      }
    }
    this.gl = null
  }

  _computeEffectiveIter(cur) {
    // 放大越深，动态增加迭代次数，避免细节糊掉
    const zoom = Math.max(0, Math.log10(1.0 / Math.max(cur.scale, 1e-12)))
    const base = cur.maxIter
    const eff = base * (1.0 + 0.28 * zoom)
    const clamped = Math.max(100, Math.min(1300, eff))
    // 量化到 4 的倍数，减少迭代阈值跳动造成的闪动
    return Math.round(clamped / 4) * 4
  }

  _isChanged(sig) {
    const p = this._lastSig
    if (!p) return true

    const scaleRel = Math.abs(sig.scale - p.scale) / Math.max(sig.scale, 1e-12)

    return (
      Math.abs(sig.x - p.x) > 1e-9 ||
      Math.abs(sig.y - p.y) > 1e-9 ||
      scaleRel > 1e-5 ||
      Math.abs(sig.iter - p.iter) > 0.5 ||
      Math.abs(sig.color - p.color) > 0.005 ||
      Math.abs(sig.glow - p.glow) > 0.001
    )
  }

  _bindQuad(posLoc) {
    const gl = this.gl
    gl.bindBuffer(gl.ARRAY_BUFFER, this.vertexBuffer)
    gl.enableVertexAttribArray(posLoc)
    gl.vertexAttribPointer(posLoc, 2, gl.FLOAT, false, 0, 0)
  }

  _renderToFBO(cur, iter, jitter, blend) {
    const gl = this.gl
    const readIndex = this.fboIndex
    const writeIndex = 1 - readIndex

    gl.bindFramebuffer(gl.FRAMEBUFFER, this.fbos[writeIndex])
    gl.viewport(0, 0, this.canvas.width, this.canvas.height)

    gl.useProgram(this.mainProgram)
    this._bindQuad(this.mainPosLoc)

    const [hiX, loX] = splitFloat(cur.centerX)
    const [hiY, loY] = splitFloat(cur.centerY)

    gl.uniform2f(this.mainUniforms.resolution, this.canvas.width, this.canvas.height)
    gl.uniform2f(this.mainUniforms.centerHi, hiX, hiY)
    gl.uniform2f(this.mainUniforms.centerLo, loX, loY)
    gl.uniform1f(this.mainUniforms.scale, cur.scale)
    gl.uniform1f(this.mainUniforms.time, performance.now() * 0.001)
    gl.uniform1f(this.mainUniforms.maxIter, iter)
    gl.uniform1f(this.mainUniforms.colorShift, cur.colorShift)
    gl.uniform1f(this.mainUniforms.glow, cur.glow)
    gl.uniform2f(this.mainUniforms.jitter, jitter[0], jitter[1])
    gl.uniform1f(this.mainUniforms.blend, blend)

    gl.activeTexture(gl.TEXTURE0)
    gl.bindTexture(gl.TEXTURE_2D, this.textures[readIndex])
    gl.uniform1i(this.mainUniforms.prevFrame, 0)

    gl.drawArrays(gl.TRIANGLES, 0, 6)

    // 交换乒乓索引：writeIndex 成为最新累积结果
    this.fboIndex = writeIndex
  }

  _blitToScreen() {
    const gl = this.gl

    gl.bindFramebuffer(gl.FRAMEBUFFER, null)
    gl.viewport(0, 0, this.canvas.width, this.canvas.height)

    gl.useProgram(this.blitProgram)
    this._bindQuad(this.blitPosLoc)

    gl.activeTexture(gl.TEXTURE0)
    gl.bindTexture(gl.TEXTURE_2D, this.textures[this.fboIndex])

    gl.uniform1i(this.blitUniforms.tex, 0)
    gl.uniform2f(this.blitUniforms.resolution, this.canvas.width, this.canvas.height)

    gl.drawArrays(gl.TRIANGLES, 0, 6)
  }

  _loop(now) {
    const dt = Math.min((now - this.lastTime) / 1000, 0.1)
    this.lastTime = now

    this.frameCount++
    this.fpsAccumulator += dt
    if (this.fpsAccumulator >= 0.5) {
      const fps = Math.round(this.frameCount / this.fpsAccumulator)
      if (this.onFpsUpdate) this.onFpsUpdate(fps)
      this.frameCount = 0
      this.fpsAccumulator = 0
    }

    // 自动缩放推进
    if (this.target.autoZoom) {
      this.target.logScale -= dt * 0.18
      if (this.target.logScale < Math.log(0.001)) {
        this.target.logScale = Math.log(1.78)
        this.target.centerX = -0.75
        this.target.centerY = 0.0
      }
    }

    // 呼吸色相
    if (this.target.autoDrift) {
      this.target.colorShift = Math.sin(now * 0.001) * 25.0
    }

    // 阻尼插值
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

    const effectiveIter = this._computeEffectiveIter(cur)

    const sig = {
      x: cur.centerX,
      y: cur.centerY,
      scale: cur.scale,
      iter: effectiveIter,
      color: cur.colorShift,
      glow: cur.glow
    }

    const changed = this._isChanged(sig)

    let needRender = false
    let jitter = [0, 0]
    let blend = 1.0

    if (changed || this.sampleCount === 0) {
      // 运动/参数变化/第一帧：单帧直接覆盖，不混合历史，避免拖影和闪动
      needRender = true
      jitter = [0, 0]
      blend = 1.0
    } else if (this.sampleCount < this.maxSamples) {
      // 静止累积：亚像素抖动 + 逐帧平均
      needRender = true
      const sampleNumber = this.sampleCount + 1
      jitter = lowDiscrepancyJitter(sampleNumber)
      blend = 1.0 / (this.sampleCount + 1)
    } else {
      // 累积完成，不再重算分形，只显示已有结果，彻底避免静止闪烁
      needRender = false
    }

    if (needRender) {
      this._renderToFBO(cur, effectiveIter, jitter, blend)

      if (changed) {
        this.sampleCount = 1
      } else {
        this.sampleCount = Math.min(this.sampleCount + 1, this.maxSamples)
      }
    }

    this._lastSig = sig

    // 无论是否重算，都把当前累积纹理贴到屏幕
    this._blitToScreen()

    this.rafId = requestAnimationFrame((t) => this._loop(t))
  }
}