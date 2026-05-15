using HolloViewer.Views;

namespace HolloViewer;

public partial class AppShell : Shell
{
	public AppShell(VideoPlayerPage videoPlayerPage)
	{
		InitializeComponent();
		Items.Add(new ShellContent
		{
			Content = videoPlayerPage,
			Route = "VideoPlayerPage"
		});
	}
}
