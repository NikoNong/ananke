package cn.lucian.ananke.installer;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.File;
import java.io.FileNotFoundException;

/**
 * 为生成的 cn.lucian.ananke.game APK 提供隔离的只读安装 URI 共享。
 */
public final class AnankeApkProvider extends ContentProvider {
    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (getContext() == null || uri == null || !"r".equals(mode)) {
            throw new FileNotFoundException("Only read-only APK serving is permitted");
        }
        String name = uri.getLastPathSegment();
        if (name == null || !name.endsWith(".apk") || name.contains("..")) {
            throw new FileNotFoundException("Invalid APK URI");
        }
        File outFile = new File(new File(getContext().getFilesDir(), "ananke_dist"), name);
        return ParcelFileDescriptor.open(outFile, ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] selectionArgs, String sortOrder) {
        return null;
    }

    @Override
    public String getType(Uri uri) {
        return "application/vnd.android.package-archive";
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        return null;
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        return 0;
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] selectionArgs) {
        return 0;
    }
}
