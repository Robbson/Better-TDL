using System;
using System.Collections.Generic;
using Markdig;

namespace TDLMarkdown
{
    public static class MarkdownConverter
    {
        private static readonly MarkdownPipeline Pipeline = CreatePipeline();

        private static MarkdownPipeline CreatePipeline()
        {
            return new MarkdownPipelineBuilder()
                .UseAdvancedExtensions()
                .UseSoftlineBreakAsHardlineBreak()
                .UseNonAsciiNoEscape()
                .Build();
        }

        public static string ToHtml(string markdown, string bulletPrefixes)
        {
            if (string.IsNullOrEmpty(markdown))
                return string.Empty;

            string normalized = NormalizeBulletPrefixes(markdown, ParseBulletPrefixes(bulletPrefixes));
            return Markdown.ToHtml(normalized, Pipeline);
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

                if (IsStandardBulletPrefix(trimmed))
                    continue;

                if (!prefixes.Contains(prefix))
                    prefixes.Add(prefix);
            }

            prefixes.Sort((a, b) => b.Length.CompareTo(a.Length));
            return prefixes;
        }

        private static bool IsStandardBulletPrefix(string prefix)
        {
            if (prefix.Length == 1)
                return ((prefix[0] == '-') || (prefix[0] == '+') || (prefix[0] == '*'));

            return false;
        }

        private static string NormalizeBulletPrefixes(string markdown, List<string> prefixes)
        {
            if (prefixes.Count == 0)
                return markdown;

            string text = markdown.Replace("\r\n", "\n").Replace('\r', '\n');
            string[] lines = text.Split('\n');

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

                foreach (string prefix in prefixes)
                {
                    if (!rest.StartsWith(prefix, StringComparison.Ordinal))
                        continue;

                    string tail = rest.Substring(prefix.Length);
                    string marker = ((tail.Length == 0) ||
                                     ((tail[0] != ' ') && (tail[0] != '\t'))) ? "- " : "-";

                    lines[nLine] = line.Substring(0, nIndent) + marker + tail;
                    break;
                }
            }

            return string.Join("\n", lines);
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
