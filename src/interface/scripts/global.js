export function transform(content) {
    const buffer = [];
    let processed = content;

    processed = processed.replaceAll("&", "&amp;")
                         .replaceAll("<", "&lt;")
                         .replaceAll(">", "&gt;")
                         .replaceAll("\n", "<br>");

    processed = processed.replace(/```([\s\S]*?)```/g, (_, code) => {
        buffer.push(code);
        return `\u0000CODE${buffer.length - 1}\u0000`;
    });

    processed = processed.replace(/\*\*(.+?)\*\*/g, "<span class = \"bold\">$1</span>");
    processed = processed.replace(/\*(.+?)\*/g, "<span class = \"italic\">$1</span>");
    processed = processed.replace(/__(.+?)__/g, "<span class = \"underline\">$1</span>");
    processed = processed.replace(/~~(.+?)~~/g, "<span class = \"crossed\">$1</span>");
    processed = processed.replace(/(^|<br>) *&gt; ?(.*?)(?=<br>|$)/g, "$1<span class = \"quote\">$2</span>");

    processed = processed.replace(/\u0000CODE(\d+)\u0000/g, (_, idx) =>
        `<pre class="code">${buffer[idx]}</pre>`
    );

    return processed;
}