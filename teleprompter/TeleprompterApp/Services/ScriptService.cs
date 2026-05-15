using System.IO.Compression;
using System.Xml.Linq;

namespace TeleprompterApp.Services;

/// <summary>Loads script text from .txt or .docx files without extra NuGet packages.</summary>
public class ScriptService
{
    private static readonly XNamespace WordNs =
        "http://schemas.openxmlformats.org/wordprocessingml/2006/main";

    public async Task<string> LoadFromFileAsync(FileResult fileResult)
    {
        await using var stream = await fileResult.OpenReadAsync();
        var ext = Path.GetExtension(fileResult.FileName).ToLowerInvariant();
        return ext == ".docx"
            ? ExtractDocxText(stream)
            : await ReadPlainTextAsync(stream);
    }

    private static async Task<string> ReadPlainTextAsync(Stream stream)
    {
        using var reader = new StreamReader(stream);
        return await reader.ReadToEndAsync();
    }

    /// <summary>
    /// Parses .docx without DocumentFormat.OpenXml — a .docx is simply a ZIP containing
    /// word/document.xml. We join &lt;w:p&gt; paragraphs with newlines and concatenate
    /// &lt;w:t&gt; text runs within each paragraph.
    /// </summary>
    private static string ExtractDocxText(Stream stream)
    {
        using var zip      = new ZipArchive(stream, ZipArchiveMode.Read);
        var       docEntry = zip.GetEntry("word/document.xml")
                            ?? throw new InvalidOperationException("Not a valid .docx file.");

        using var xmlStream = docEntry.Open();
        var       xdoc      = XDocument.Load(xmlStream);

        var paragraphs = xdoc.Descendants(WordNs + "p");
        return string.Join("\n", paragraphs.Select(p =>
            string.Concat(p.Descendants(WordNs + "t").Select(t => t.Value))));
    }
}
