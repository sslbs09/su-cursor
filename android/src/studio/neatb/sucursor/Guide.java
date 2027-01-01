package studio.neatb.sucursor;

import android.app.AlertDialog;
import android.net.Uri;
import android.view.ViewGroup;
import android.webkit.*;

/** The same standalone guide that ships in the PC archive, with local anchors only. */
final class Guide {
    private static final String PAGE="file:///android_asset/Start.html";
    static void open(Home h){
        if(WebView.getCurrentWebViewPackage()==null){h.message("guideMissing");return;}
        try{
            WebView web=new WebView(h);
            WebSettings settings=web.getSettings();
            settings.setJavaScriptEnabled(false);
            settings.setBlockNetworkLoads(true);
            settings.setAllowFileAccess(false);
            settings.setAllowContentAccess(false);
            settings.setBuiltInZoomControls(true);
            settings.setDisplayZoomControls(false);
            web.setWebViewClient(new WebViewClient(){
                private boolean opened;
                @Override public void onPageFinished(WebView view,String url){
                    if(opened||!PAGE.equals(url))return;
                    opened=true;
                    // Resolve the anchor at the dialog's final width, after the images have loaded.
                    view.postOnAnimation(()->{if(view.isAttachedToWindow())view.loadUrl(PAGE+"#model");});
                }
                @Override public boolean shouldOverrideUrlLoading(WebView view,WebResourceRequest request){
                    Uri u=request.getUrl();
                    return !PAGE.equals(u.buildUpon().fragment(null).build().toString());
                }
            });
            AlertDialog dialog=new AlertDialog.Builder(h).setView(web)
                .setPositiveButton(h.t("cancelUpdate"),null).create();
            dialog.setOnDismissListener(d->{
                if(web.getParent() instanceof ViewGroup)((ViewGroup)web.getParent()).removeView(web);
                web.destroy();
            });
            dialog.show();
            dialog.getWindow().setLayout(ViewGroup.LayoutParams.MATCH_PARENT,ViewGroup.LayoutParams.MATCH_PARENT);
            web.loadUrl(PAGE);
        }catch(RuntimeException unavailable){h.message("guideMissing");}
    }
}
