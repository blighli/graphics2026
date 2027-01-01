export const FRACTAL_PRESETS = [
    {
        name: 'overview',
        label: '经典全景',
        centerX: -0.75,
        centerY: 0.0,
        scale: 1.78,
        maxIter: 350
    },
    {
        name: 'seahorse',
        label: '海马谷',
        centerX: -0.743643887,
        centerY: 0.131825904,
        scale: 0.008,
        maxIter: 600
    },
    {
        name: 'elephant',
        label: '大象谷',
        centerX: 0.285,
        centerY: 0.01,
        scale: 0.018,
        maxIter: 550
    },
    {
        name: 'satellite',
        label: '卫星分形',
        centerX: -1.754877666,
        centerY: 0.0,
        scale: 0.045,
        maxIter: 600
    },
    {
        name: 'antenna',
        label: '天线尖端',
        centerX: -1.99,
        centerY: 0.0,
        scale: 0.22,
        maxIter: 500
    }
]

export const DEFAULT_TARGET_PARAMS = {
    centerX: -0.75,
    centerY: 0.0,
    logScale: Math.log(1.78), // 对数缩放，用于实现指数级均匀平滑过渡
    maxIter: 350,
    colorShift: 0.0,
    glow: 1.15,
    aa: true,
    autoZoom: false,
    autoDrift: false
}