using System;
using System.Collections.Generic;
using System.IO;
using Markdig;
using Markdig.Renderers;
using Markdig.Renderers.Html;
using Markdig.Syntax;

namespace TDLMarkdown
{
    public static class MarkdownConverter
    {
        private static readonly MarkdownPipeline Pipeline = CreatePipeline(true);
        private static readonly MarkdownPipeline PipelineNoHtml = CreatePipeline(false);

        // Normalized markdown plus the original bullet text for each 0-based source line.
        // Markdig's ListItemBlock.Line points back into this normalized text.
        private sealed class NormalizedMarkdown
        {
            public string Text;
            public string[] LineMarkers;
        }

        private static MarkdownPipeline CreatePipeline(bool allowRawHtml)
        {
            MarkdownPipelineBuilder builder = new MarkdownPipelineBuilder()
                .UseAdvancedExtensions()
                .UseSoftlineBreakAsHardlineBreak()
                .UseNonAsciiNoEscape();

            if (!allowRawHtml)
                builder.DisableHtml();

            return builder.Build();
        }

        public static string ToHtml(string markdown, string bulletPrefixes, bool allowRawHtml = true)
        {
            if (string.IsNullOrEmpty(markdown))
                return string.Empty;

            // TDL-specific prefixes are rewritten to standard Markdown list markers
            // before parsing, keeping their original text for the HTML renderer.
            NormalizedMarkdown normalized = NormalizeBulletPrefixes(markdown, ParseBulletPrefixes(bulletPrefixes));
            MarkdownPipeline pipeline = allowRawHtml ? Pipeline : PipelineNoHtml;
            MarkdownDocument document = Markdown.Parse(normalized.Text, pipeline);
            AnnotateListItemBullets(document, normalized.LineMarkers);

            // Render the already-parsed document so attributes added above are emitted.
            using (StringWriter writer = new StringWriter())
            {
                HtmlRenderer renderer = new HtmlRenderer(writer);
                pipeline.Setup(renderer);
                renderer.Render(document);
                writer.Flush();
                return writer.ToString();
            }
        }

        private static void AnnotateListItemBullets(ContainerBlock container, string[] lineMarkers)
        {
            foreach (Block block in container)
            {
                if (block is ListItemBlock item)
                {
                    // ListItemBlock.Line is the 0-based line where the list marker
                    // appeared in the normalized markdown.
                    if ((item.Line >= 0) &&
                        (item.Line < lineMarkers.Length) &&
                        !string.IsNullOrEmpty(lineMarkers[item.Line]))
                    {
                        HtmlAttributes attributes = item.TryGetAttributes();

                        if (attributes == null)
                        {
                            attributes = new HtmlAttributes();
                            item.SetAttributes(attributes);
                        }

                        // CSS reads this with content: attr(data-bullet) to draw
                        // the original prefix instead of the browser's list bullet.
                        attributes.AddProperty("data-bullet", lineMarkers[item.Line]);
                    }
                }

                if (block is ContainerBlock childContainer)
                    AnnotateListItemBullets(childContainer, lineMarkers);
            }
        }

        private static List<string> ParseBulletPrefixes(string bulletPrefixes)
        {
            var prefixes = new List<string>();

            if (string.IsNullOrEmpty(bulletPrefixes))
                return prefixes;

            foreach (string rawLine in bulletPrefixes.Split('\n'))
            {
                string prefix = rawLine.TrimEnd('\r');

                if (string.IsNullOrWhiteSpace(prefix))
                    continue;

                string trimmed = prefix.TrimEnd();

                // Standard Markdown markers already work and must not be rewritten.
                if (IsStandardBulletPrefix(trimmed))
                    continue;

                if (!prefixes.Contains(prefix))
                    prefixes.Add(prefix);
            }

            // Match longer prefixes first so "-> " wins over "-" if both are configured.
            prefixes.Sort((a, b) => b.Length.CompareTo(a.Length));
            return prefixes;
        }

        private static bool IsStandardBulletPrefix(string prefix)
        {
            if (prefix.Length == 1)
                return ((prefix[0] == '-') || (prefix[0] == '+') || (prefix[0] == '*'));

            return false;
        }

        private static NormalizedMarkdown NormalizeBulletPrefixes(string markdown, List<string> prefixes)
        {
            // Normalize line endings so array indexes match Markdig's line numbers.
            string text = markdown.Replace("\r\n", "\n").Replace('\r', '\n');
            string[] lines = text.Split('\n');
            string[] lineMarkers = new string[lines.Length];

            if (prefixes.Count > 0)
            {
                // Track fenced code blocks so prefixes inside them are left untouched.
                char fenceChar = '\0';
                int fenceLength = 0;

                for (int nLine = 0; nLine < lines.Length; nLine++)
                {
                    string line = lines[nLine];
                    int nIndent = 0;

                    while ((nIndent < line.Length) && ((line[nIndent] == ' ') || (line[nIndent] == '\t')))
                        nIndent++;

                    if ((nIndent <= 3) && TryGetFence(line, nIndent, out char ch, out int len))
                    {
                        if (fenceChar == '\0')
                        {
                            fenceChar = ch;
                            fenceLength = len;
                            continue;
                        }

                        if ((ch == fenceChar) && (len >= fenceLength) && string.IsNullOrWhiteSpace(line.Substring(nIndent + len).TrimStart(ch)))
                        {
                            fenceChar = '\0';
                            fenceLength = 0;
                            continue;
                        }
                    }

                    if (fenceChar != '\0')
                        continue;

                    string rest = line.Substring(nIndent);
                    string markerText = null;

                    // Rewrite a line-leading TDL bullet prefix to a standard "-"
                    // item while remembering its original text for data-bullet.
                    foreach (string prefix in prefixes)
                    {
                        if (!rest.StartsWith(prefix, StringComparison.Ordinal))
                            continue;

                        markerText = prefix.TrimEnd();

                        // Preserve any extra space/tab following the prefix; only
                        // add one space if the content starts immediately after it.
                        string tail = rest.Substring(prefix.Length);
                        string marker = ((tail.Length == 0) ||
                                         ((tail[0] != ' ') && (tail[0] != '\t'))) ? "- " : "-";

                        lines[nLine] = line.Substring(0, nIndent) + marker + tail;
                        break;
                    }

                    // Standard "-", "+" and "*" items also keep their literal
                    // marker so CSS can reproduce the plain editor output.
                    lineMarkers[nLine] = markerText ?? GetStandardBulletMarker(rest);
                }
            }
            else
            {
                // No custom prefixes configured: still record standard bullet markers.
                for (int nLine = 0; nLine < lines.Length; nLine++)
                {
                    int nIndent = 0;

                    while ((nIndent < lines[nLine].Length) && ((lines[nLine][nIndent] == ' ') || (lines[nLine][nIndent] == '\t')))
                        nIndent++;

                    lineMarkers[nLine] = GetStandardBulletMarker(lines[nLine].Substring(nIndent));
                }
            }

            return new NormalizedMarkdown
            {
                Text = string.Join("\n", lines),
                LineMarkers = lineMarkers,
            };
        }

        private static string GetStandardBulletMarker(string rest)
        {
            if (string.IsNullOrEmpty(rest))
                return null;

            char ch = rest[0];

            if ((ch != '-') && (ch != '+') && (ch != '*'))
                return null;

            // Markdown requires whitespace (or end of line) after the bullet.
            if ((rest.Length == 1) || (rest[1] == ' ') || (rest[1] == '\t'))
                return ch.ToString();

            return null;
        }

        private static bool TryGetFence(string line, int nIndent, out char fenceChar, out int fenceLength)
        {
            fenceChar = '\0';
            fenceLength = 0;

            if (nIndent >= line.Length)
                return false;

            char ch = line[nIndent];

            if ((ch != '`') && (ch != '~'))
                return false;

            int len = 0;

            while (((nIndent + len) < line.Length) && (line[nIndent + len] == ch))
                len++;

            if (len < 3)
                return false;

            // A backtick fence's info string cannot itself contain a backtick.
            if (ch == '`')
            {
                string info = line.Substring(nIndent + len);

                if (info.IndexOf('`') >= 0)
                    return false;
            }

            fenceChar = ch;
            fenceLength = len;
            return true;
        }
    }
}
