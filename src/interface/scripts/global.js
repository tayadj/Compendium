export function transform(content) {
    let processed = content;

    processed = content.replaceAll("&", "&amp;")
                       .replaceAll("<", "&lt;")
                       .replaceAll(">", "&gt;")
                       .replaceAll("\n", "<br>");

    processed = processed.replace(/\*\*(.*?)\*\*/g, "<span class = \"bold\">$1</span>");
    processed = processed.replace(/(^|<br>) *&gt; ?(.*?)(?=<br>|$)/g, "$1<span class = \"quote\">$2</span>");

    return processed;
}