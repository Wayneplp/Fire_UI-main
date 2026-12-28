// Shared UI components. All assets ship with the application and work offline.
const monitorComponents = (() => {
    const tone = state => ({
        '正常':'green', '在线':'green', '异常':'amber', '火警':'red', '报警':'red',
        '故障':'amber', '预警':'amber', '初始化':'blue', '离线':'grey', '待同步':'blue'
    })[state] || 'grey';

    function install(app) {
        app.component('state-tag', {
            props:['text'], setup:()=>({tone}),
            template:'<span class="tag" :class="tone(text)">{{ text }}</span>'
        });
        app.component('io-strip', {
            props:['label','values'],
            template:`<div class="io-strip"><span class="muted">{{ label }}</span>
                <span v-for="n in 8" :key="n" :class="['pin',{lit:values?.[n-1]}]"
                    :aria-label="label + n + (values?.[n-1] == null ? '未知' : values[n-1] ? '开' : '关')">
                    {{ n }}<small>{{ values?.[n-1] == null ? '—' : values[n-1] ? '开' : '关' }}</small>
                </span></div>`
        });
        app.component('can-status', {
            props:['connection','error','demo'],
            template:`<span class="connection">
                <span v-if="demo" class="amber">模拟环境　</span>
                <span :class="!error && connection.is_connected ? 'green':'amber'">
                    {{ error ? '通信异常' : connection.is_connected ? 'CAN 已连接' : 'CAN 未连接' }}
                </span>
                <span v-if="!error && connection.is_connected"> {{ connection.pcan_info?.Channel }}</span>
            </span>`
        });
    }
    return {install, tone};
})();
