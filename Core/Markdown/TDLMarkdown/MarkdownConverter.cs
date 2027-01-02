using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using Markdig;
using Markdig.Helpers;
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
            public string[] Lines;
            public string[] LineMarkers;
        }

        // MSHTML does not support CSS tab-size, so code-block tabs are expanded
        // using the parsed code blocks rather than a source-level fence scan,
        // which would miss fences nested inside lists.
        private sealed class TabExpandingCodeBlockRenderer : CodeBlockRenderer
        {
            private readonly string[] sourceLines;
            private readonly int tabWidth;

            public TabExpandingCodeBlockRenderer(string[] sourceLines, int tabWidth)
            {
                this.sourceLines = sourceLines;
                this.tabWidth = Math.Max(1, tabWidth);
            }

            protected override void Write(HtmlRenderer renderer, CodeBlock obj)
            {
                FencedCodeBlock fenced = obj as FencedCodeBlock;

                if ((fenced != null) && TryBuildFencedLines(fenced, sourceLines, out StringLineGroup lines))
                {
                    StringLineGroup original = obj.Lines;
                    obj.Lines = lines;

                    try
                    {
                        base.Write(renderer, obj);
                    }
                    finally
                    {
                        obj.Lines = original;
                    }

                    return;
                }

                ExpandSliceTabs(obj);
                base.Write(renderer, obj);
            }

            private void ExpandSliceTabs(CodeBlock obj)
            {
                StringLineGroup lines = obj.Lines;

                for (int i = 0; i < lines.Count; i++)
                {
                    StringLine line = lines.Lines[i];

                    if (line.Slice.IndexOf('\t') < 0)
                        continue;

                    string expanded = ExpandTabs(line.Slice.ToString(), tabWidth);
                    lines.Lines[i] = new StringLine(new StringSlice(expanded), line.Line, line.Position, line.Column);
                }
            }

            private bool TryBuildFencedLines(FencedCodeBlock fenced, string[] sourceLines, out StringLineGroup lines)
            {
                lines = new StringLineGroup(1);

                if ((fenced.Line < 0) || (fenced.Line >= sourceLines.Length))
                    return false;

                string fenceLine = sourceLines[fenced.Line];
                int fenceIndent = 0;

                while ((fenceIndent < fenceLine.Length) && ((fenceLine[fenceIndent] == ' ') || (fenceLine[fenceIndent] == '\t')))
                    fenceIndent++;

                if (fenceIndent >= fenceLine.Length)
                    return false;

                char fenceChar = fenceLine[fenceIndent];

                if ((fenceChar != '`') && (fenceChar != '~'))
                    return false;

                int baselineWidth = GetExpandedColumn(fenceLine, fenceIndent);
                StringLineGroup result = new StringLineGroup(Math.Max(1, fenced.Lines.Count));

                for (int i = 0; i < fenced.Lines.Count; i++)
                {
                    int lineNumber = fenced.Lines.Lines[i].Line;

                    if ((lineNumber < 0) || (lineNumber >= sourceLines.Length))
                        return false;

                    string line = ExpandTabs(sourceLines[lineNumber], tabWidth);
                    int leadingSpaces = 0;

                    while ((leadingSpaces < line.Length) && (line[leadingSpaces] == ' '))
                        leadingSpaces++;

                    int remove = Math.Min(baselineWidth, leadingSpaces);
                    result.Add(new StringSlice(line.Substring(remove)));
                }

                lines = result;
                return true;
            }

            private int GetExpandedColumn(string line, int length)
            {
                int column = 0;

                for (int i = 0; i < length; i++)
                {
                    if (line[i] == '\t')
                        column += tabWidth - (column % tabWidth);
                    else
                        column++;
                }

                return column;
            }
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

        public static string ToHtml(string markdown, string bulletPrefixes, bool allowRawHtml = true, int tabWidth = 2)
        {
            if (string.IsNullOrEmpty(markdown))
                return string.Empty;

            // TDL-specific prefixes are rewritten to standard Markdown list markers
            // before parsing, keeping their original text for the HTML renderer.
            NormalizedMarkdown normalized = NormalizeSource(markdown, ParseBulletPrefixes(bulletPrefixes));
            MarkdownPipeline pipeline = allowRawHtml ? Pipeline : PipelineNoHtml;
            MarkdownDocument document = Markdown.Parse(normalized.Text, pipeline);
            AnnotateListItemBullets(document, normalized.LineMarkers);

            // Render the already-parsed document so attributes added above are emitted.
            using (StringWriter writer = new StringWriter())
            {
                HtmlRenderer renderer = new HtmlRenderer(writer);
                pipeline.Setup(renderer);

                TabExpandingCodeBlockRenderer codeRenderer = new TabExpandingCodeBlockRenderer(normalized.Lines, tabWidth);

                if (!renderer.ObjectRenderers.Replace<CodeBlockRenderer>(codeRenderer))
                    renderer.ObjectRenderers.Add(codeRenderer);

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

        private static NormalizedMarkdown NormalizeSource(string markdown, List<string> prefixes)
        {
            // Normalize line endings so array indexes match Markdig's line numbers.
            string text = markdown.Replace("\r\n", "\n").Replace('\r', '\n');
            string[] lines = text.Split('\n');
            string[] lineMarkers = new string[lines.Length];

            // Track fenced code blocks so prefixes inside them are left untouched.
            char fenceChar = '\0';
            int fenceLength = 0;

            for (int nLine = 0; nLine < lines.Length; nLine++)
            {
                string line = lines[nLine];
                int nIndent = 0;

                while ((nIndent < line.Length) && ((line[nIndent] == ' ') || (line[nIndent] == '\t')))
                    nIndent++;

                if (TryGetFence(line, nIndent, out char ch, out int len))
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

            return new NormalizedMarkdown
            {
                Text = string.Join("\n", lines),
                Lines = lines,
                LineMarkers = lineMarkers,
            };
        }

        private static string ExpandTabs(string line, int tabWidth)
        {
            if (line.IndexOf('\t') < 0)
                return line;

            StringBuilder builder = new StringBuilder(line.Length);
            int column = 0;

            foreach (char ch in line)
            {
                if (ch == '\t')
                {
                    int spaces = tabWidth - (column % tabWidth);
                    builder.Append(' ', spaces);
                    column += spaces;
                }
                else
                {
                    builder.Append(ch);
                    column++;
                }
            }

            return builder.ToString();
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
