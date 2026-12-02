// release_archives.rs - comprehensive multi-format release builder for Chicago-95.
//
// std-only, compiled with plain `rustc`:
//
//   rustc --edition 2021 -O -o release_archives release_archives.rs
//
// All formats seen in the v0.1.5.2 release assets are produced from one staged
// bundle: tar (many codecs), cpio, 7z method variants, zip, rar, zpaq and
// standalone compressed BIOS images.  Missing optional tools are skipped with
// a warning instead of failing the whole release.

use std::env;
use std::fs::{self, File};
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

const DEFLATE_SCRIPT: &str = "import sys,zlib\nd=open(sys.argv[1],'rb').read()\nc=zlib.compressobj(9,zlib.DEFLATED,-15)\nsys.stdout.buffer.write(c.compress(d)+c.flush())\n";

fn fail(msg: impl std::fmt::Display) -> ! {
    eprintln!("release_archives: {}", msg);
    std::process::exit(1);
}

fn tool_available(name: &str) -> bool {
    if let Some(paths) = env::var_os("PATH") {
        for dir in env::split_paths(&paths) {
            if dir.join(name).is_file() {
                return true;
            }
        }
    }
    false
}

fn run(program: &str, args: &[&str], cwd: Option<&Path>) {
    println!("  + {} {}", program, args.join(" "));
    let mut cmd = Command::new(program);
    cmd.args(args);
    if let Some(dir) = cwd {
        cmd.current_dir(dir);
    }
    match cmd.status() {
        Ok(status) if status.success() => (),
        Ok(status) => fail(format!("{} exited with {}", program, status)),
        Err(e) => fail(format!("{}: {}", program, e)),
    }
}

fn capture(program: &str, args: &[&str], cwd: Option<&Path>) -> Option<String> {
    let mut cmd = Command::new(program);
    cmd.args(args);
    if let Some(dir) = cwd {
        cmd.current_dir(dir);
    }
    match cmd.output() {
        Ok(out) if out.status.success() => {
            Some(String::from_utf8_lossy(&out.stdout).into_owned())
        }
        Ok(out) => {
            eprintln!(
                "release_archives: warning: {} failed ({}) - skipping",
                program, out.status
            );
            None
        }
        Err(e) => {
            eprintln!(
                "release_archives: warning: {} unavailable ({}) - skipping",
                program, e
            );
            None
        }
    }
}

fn file_name(path: &Path) -> String {
    path.file_name().unwrap_or_default().to_string_lossy().into_owned()
}

fn compress(input: &Path, output: &Path, program: &str, args: &[&str]) {
    let file = File::create(output)
        .unwrap_or_else(|e| fail(format!("{}: {}", output.display(), e)));
    let input_s = input.to_string_lossy();
    println!(
        "  + {} {} -> {}",
        program,
        args.join(" "),
        file_name(output)
    );
    let mut cmd = Command::new(program);
    cmd.args(args).arg(input_s.as_ref()).stdout(Stdio::from(file));
    match cmd.status() {
        Ok(status) if status.success() => (),
        Ok(status) => fail(format!("{} exited with {}", program, status)),
        Err(e) => fail(format!("{}: {}", program, e)),
    }
    let size = fs::metadata(output).map(|m| m.len()).unwrap_or(0);
    println!("    {:>12} bytes  {}", size, file_name(output));
}

fn try_emit(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    program: &str,
    args: &[&str],
    input: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available(program) {
        eprintln!("  skip {} ({} not installed)", suffix, program);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    compress(input, &out, program, args);
    names.push(file_name(&out));
}

fn try_copy(out_dir: &Path, base: &str, suffix: &str, input: &Path, names: &mut Vec<String>) {
    let out = out_dir.join(format!("{}{}", base, suffix));
    fs::copy(input, &out)
        .unwrap_or_else(|e| fail(format!("{}: {}", out.display(), e)));
    println!("    {:>12} bytes  {}", fs::metadata(&out).map(|m| m.len()).unwrap_or(0), file_name(&out));
    names.push(file_name(&out));
}

fn try_lrzip(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    backend: Option<&str>,
    input: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("lrzip") {
        eprintln!("  skip {} (lrzip not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let in_s = input.to_string_lossy().into_owned();
    let mut args: Vec<&str> = vec!["-q", "-L9"];
    if let Some(flag) = backend {
        args.push(flag);
    }
    args.extend_from_slice(&["-o", out_s.as_str(), in_s.as_str()]);
    run("lrzip", &args, None);
    names.push(file_name(&out));
}

fn try_lzfse(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    input: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("lzfse") {
        eprintln!("  skip {} (lzfse not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let in_s = input.to_string_lossy().into_owned();
    let out_s = out.to_string_lossy().into_owned();
    run(
        "lzfse",
        &["-encode", "-i", in_s.as_str(), "-o", out_s.as_str()],
        None,
    );
    let size = fs::metadata(&out).map(|m| m.len()).unwrap_or(0);
    println!("    {:>12} bytes  {}", size, file_name(&out));
    names.push(file_name(&out));
}

fn try_lizard(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    input: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("lizard") {
        eprintln!("  skip {} (lizard not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let in_s = input.to_string_lossy().into_owned();
    let out_s = out.to_string_lossy().into_owned();
    run("lizard", &["-z", "-49", "-f", in_s.as_str(), out_s.as_str()], None);
    let size = fs::metadata(&out).map(|m| m.len()).unwrap_or(0);
    println!("    {:>12} bytes  {}", size, file_name(&out));
    names.push(file_name(&out));
}

fn try_rzip(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    input: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("rzip") {
        eprintln!("  skip {} (rzip not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let in_s = input.to_string_lossy().into_owned();
    let out_s = out.to_string_lossy().into_owned();
    run("rzip", &["-9", "-k", "-f", "-o", out_s.as_str(), in_s.as_str()], None);
    let size = fs::metadata(&out).map(|m| m.len()).unwrap_or(0);
    println!("    {:>12} bytes  {}", size, file_name(&out));
    names.push(file_name(&out));
}

fn try_zip_method(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    method: &str,
    tar: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("7z") {
        eprintln!("  skip {} (7z not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let tar_s = tar.to_string_lossy().into_owned();
    let method_flag = format!("-mm={}", method);
    let args = [
        "a",
        "-tzip",
        "-mx=9",
        method_flag.as_str(),
        "-y",
        out_s.as_str(),
        tar_s.as_str(),
    ];
    run("7z", &args, None);
    names.push(file_name(&out));
}

fn try_rar(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    level: &str,
    bundle: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("rar") {
        eprintln!("  skip {} (rar not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let bundle_s = file_name(bundle);
    run(
        "rar",
        &["a", "-r", level, "-ep1", out_s.as_str(), bundle_s.as_str()],
        bundle.parent(),
    );
    names.push(file_name(&out));
}

fn try_zpaq(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    level: &str,
    bundle: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("zpaq") {
        eprintln!("  skip {} (zpaq not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let bundle_s = file_name(bundle);
    run(
        "zpaq",
        &["a", out_s.as_str(), bundle_s.as_str(), level],
        bundle.parent(),
    );
    names.push(file_name(&out));
}

fn try_sevenz(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    method: &str,
    extra: &[&str],
    tar: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available("7z") {
        eprintln!("  skip {} (7z not installed)", suffix);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let tar_s = tar.to_string_lossy().into_owned();
    let mut args: Vec<String> = vec![
        "a".into(),
        "-t7z".into(),
        "-mx=9".into(),
        format!("-m0={}", method),
        "-y".into(),
        out_s,
        tar_s,
    ];
    for item in extra {
        args.push((*item).to_string());
    }
    let refs: Vec<&str> = args.iter().map(|s| s.as_str()).collect();
    run("7z", &refs, None);
    names.push(file_name(&out));
}

fn try_dir_archive(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    program: &str,
    template: &[&str],
    bundle: &Path,
    names: &mut Vec<String>,
) {
    if !tool_available(program) {
        eprintln!("  skip {} ({} not installed)", suffix, program);
        return;
    }
    let out = out_dir.join(format!("{}{}", base, suffix));
    let out_s = out.to_string_lossy().into_owned();
    let bundle_s = file_name(bundle);
    let args: Vec<String> = template
        .iter()
        .map(|a| a.replace("{OUT}", &out_s).replace("{BUNDLE}", &bundle_s))
        .collect();
    let refs: Vec<&str> = args.iter().map(|s| s.as_str()).collect();
    run(program, &refs, bundle.parent());
    names.push(file_name(&out));
}

fn write_checksums(out_dir: &Path, names: &[String], program: &str, dest: &str) {
    let refs: Vec<&str> = names.iter().map(|s| s.as_str()).collect();
    if let Some(text) = capture(program, &refs, Some(out_dir)) {
        let path = out_dir.join(dest);
        fs::write(&path, text)
            .unwrap_or_else(|e| fail(format!("{}: {}", path.display(), e)));
        println!("  wrote {}", dest);
    }
}

fn usage() {
    println!(
        "Usage: release_archives BUNDLE_DIR OUTPUT_DIR NAME [options]\n\
         \n\
         Options:\n\
           --bios-image PATH      also emit standalone compressed BIOS images\n\
           --manifest-tool PATH   C manifest tool used to create MANIFEST.tsv\n\
           -h, --help             show this help"
    );
}

struct Options {
    bundle: PathBuf,
    out: PathBuf,
    name: String,
    bios_image: Option<PathBuf>,
    manifest_tool: Option<PathBuf>,
}

fn parse_args() -> Options {
    let mut it = env::args().skip(1);
    let bundle = match it.next() {
        Some(v) => PathBuf::from(v),
        None => {
            usage();
            std::process::exit(2);
        }
    };
    let out = match it.next() {
        Some(v) => PathBuf::from(v),
        None => {
            usage();
            std::process::exit(2);
        }
    };
    let name = match it.next() {
        Some(v) => v,
        None => {
            usage();
            std::process::exit(2);
        }
    };
    let mut bios_image = None;
    let mut manifest_tool = None;
    while let Some(arg) = it.next() {
        match arg.as_str() {
            "--bios-image" => bios_image = it.next().map(PathBuf::from),
            "--manifest-tool" => manifest_tool = it.next().map(PathBuf::from),
            "-h" | "--help" => {
                usage();
                std::process::exit(0);
            }
            other => fail(format!("unknown option: {}", other)),
        }
    }
    Options {
        bundle,
        out,
        name,
        bios_image,
        manifest_tool,
    }
}

fn main() {
    let opts = parse_args();
    if !opts.bundle.is_dir() {
        fail(format!("bundle directory not found: {}", opts.bundle.display()));
    }
    fs::create_dir_all(&opts.out)
        .unwrap_or_else(|e| fail(format!("{}: {}", opts.out.display(), e)));

    let tmp = env::temp_dir().join(format!("chicago95-release-{}", std::process::id()));
    fs::create_dir_all(&tmp)
        .unwrap_or_else(|e| fail(format!("{}: {}", tmp.display(), e)));
    let tar = tmp.join("bundle.tar");
    let cpio = tmp.join("bundle.cpio");

    println!("==> Creating uncompressed tar/cpio intermediates");
    let tar_s = tar.to_string_lossy().into_owned();
    let bundle_s = opts.bundle.to_string_lossy().into_owned();
    run("tar", &["-cf", tar_s.as_str(), "-C", bundle_s.as_str(), "."], None);
    let cpio_cmd = format!(
        "cd {} && find . -print0 | cpio --null -o -H newc > {}",
        shell_quote(&bundle_s),
        shell_quote(&cpio.to_string_lossy())
    );
    run("sh", &["-c", &cpio_cmd], None);

    let mut names: Vec<String> = Vec::new();
    let base = opts.name.as_str();

    println!("==> Tar variants");
    try_copy(&opts.out, base, ".tar", &tar, &mut names);
    try_emit(&opts.out, base, ".tar.gz", "gzip", &["-9", "-n", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-gzip-1.tar.gz", "gzip", &["-1", "-n", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.bz2", "bzip2", &["-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-bzip2-1.tar.bz2", "bzip2", &["-1", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.bz3", "bzip3", &["-b", "8", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.br", "brotli", &["-q", "11", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-brotli-q9.tar.br", "brotli", &["-q", "9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-brotli-q5.tar.br", "brotli", &["-q", "5", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-brotli-q0.tar.br", "brotli", &["-q", "0", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.xz", "xz", &["-T0", "-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-xz-9e.tar.xz", "xz", &["-T0", "-9e", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.fast.xz", "xz", &["-T0", "-0", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.lzma", "xz", &["--format=lzma", "-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.lz", "lzip", &["-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-lzip-1.tar.lz", "lzip", &["-1", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.lzo", "lzop", &["-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.lz4", "lz4", &["-9", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-lz4-hc12.tar.lz4", "lz4", &["-12", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-lz4-fast.tar.lz4", "lz4", &["-1", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.zst", "zstd", &["-q", "-T0", "-12", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-zstd-ultra.tar.zst", "zstd", &["-q", "-T0", "-19", "--ultra", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-zstd-22.tar.zst", "zstd", &["-q", "-T0", "-22", "--ultra", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.fast.zst", "zstd", &["-q", "-T0", "-1", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.Z", "compress", &["-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.sz", "snzip", &["-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-snappy-raw.tar.sz", "snzip", &["-t", "raw", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-snappy-hadoop.tar.sz", "snzip", &["-t", "hadoop-snappy", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, "-snappy-framing.tar.sz", "snzip", &["-t", "framing", "-c"], &tar, &mut names);
    try_emit(&opts.out, base, ".tar.deflate", "python3", &["-c", DEFLATE_SCRIPT], &tar, &mut names);
    try_lrzip(&opts.out, base, ".tar.lrz", None, &tar, &mut names);
    try_lrzip(&opts.out, base, "-lrzip-zpaq.tar.lrz", Some("-z"), &tar, &mut names);
    try_lrzip(&opts.out, base, "-lrzip-bzip2.tar.lrz", Some("-b"), &tar, &mut names);
    try_lrzip(&opts.out, base, "-lrzip-gzip.tar.lrz", Some("-g"), &tar, &mut names);
    try_lrzip(&opts.out, base, "-lrzip-lzo.tar.lrz", Some("-l"), &tar, &mut names);
    try_lzfse(&opts.out, base, ".tar.lzfse", &tar, &mut names);
    try_lizard(&opts.out, base, ".tar.lizard", &tar, &mut names);
    try_rzip(&opts.out, base, ".tar.rz", &tar, &mut names);

    println!("==> CPIO variants");
    try_copy(&opts.out, base, ".cpio", &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.gz", "gzip", &["-9", "-n", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.bz2", "bzip2", &["-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.bz3", "bzip3", &["-b", "8", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.xz", "xz", &["-T0", "-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.zst", "zstd", &["-q", "-T0", "-12", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.lz4", "lz4", &["-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.br", "brotli", &["-q", "11", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.lz", "lzip", &["-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.lzo", "lzop", &["-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.lzma", "xz", &["--format=lzma", "-9", "-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.sz", "snzip", &["-c"], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.deflate", "python3", &["-c", DEFLATE_SCRIPT], &cpio, &mut names);
    try_emit(&opts.out, base, ".cpio.Z", "compress", &["-c"], &cpio, &mut names);
    try_lrzip(&opts.out, base, ".cpio.lrz", None, &cpio, &mut names);
    try_lzfse(&opts.out, base, ".cpio.lzfse", &cpio, &mut names);
    try_lizard(&opts.out, base, ".cpio.lizard", &cpio, &mut names);
    try_rzip(&opts.out, base, ".cpio.rz", &cpio, &mut names);

    println!("==> 7z method variants");
    try_sevenz(&opts.out, base, ".7z", "LZMA2", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-lzma.7z", "LZMA", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-lz77-lzma.7z", "LZMA", &["-md=64m"], &tar, &mut names);
    try_sevenz(&opts.out, base, "-ppmd.7z", "PPMd", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-deflate.7z", "Deflate", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-deflate64.7z", "Deflate64", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-bzip2.7z", "BZip2", &[], &tar, &mut names);
    try_sevenz(&opts.out, base, "-store.7z", "Copy", &[], &tar, &mut names);

    println!("==> Whole-directory archives");
    try_dir_archive(&opts.out, base, ".zip", "zip", &["-9", "-r", "{OUT}", "{BUNDLE}"], &opts.bundle, &mut names);
    try_zip_method(&opts.out, base, "-zip-bzip2.zip", "BZip2", &tar, &mut names);
    try_zip_method(&opts.out, base, "-zip-lzma.zip", "LZMA", &tar, &mut names);
    try_zip_method(&opts.out, base, "-zip-ppmd.zip", "PPMd", &tar, &mut names);
    try_zip_method(&opts.out, base, "-zip-deflate64.zip", "Deflate64", &tar, &mut names);
    try_zip_method(&opts.out, base, "-zip-store.zip", "Copy", &tar, &mut names);
    try_rar(&opts.out, base, ".rar", "-m5", &opts.bundle, &mut names);
    try_rar(&opts.out, base, "-rar-m0.rar", "-m0", &opts.bundle, &mut names);
    try_rar(&opts.out, base, "-rar-m1.rar", "-m1", &opts.bundle, &mut names);
    try_rar(&opts.out, base, "-rar-m3.rar", "-m3", &opts.bundle, &mut names);
    try_zpaq(&opts.out, base, ".zpaq", "-m5", &opts.bundle, &mut names);
    try_zpaq(&opts.out, base, "-zpaq-m0.zpaq", "-m0", &opts.bundle, &mut names);
    try_zpaq(&opts.out, base, "-zpaq-m1.zpaq", "-m1", &opts.bundle, &mut names);
    try_zpaq(&opts.out, base, "-zpaq-m3.zpaq", "-m3", &opts.bundle, &mut names);

    if let Some(ref image) = opts.bios_image {
        if image.is_file() {
            println!("==> Standalone 1 GB BIOS image");
            try_emit(&opts.out, base, "-bios.bin.zst", "zstd", &["-q", "-T0", "-3", "-c"], image, &mut names);
            try_emit(&opts.out, base, "-bios.bin.xz", "xz", &["-T0", "-1", "-c"], image, &mut names);
            try_emit(&opts.out, base, "-bios.bin.br", "brotli", &["-q", "5", "-c"], image, &mut names);
            try_emit(&opts.out, base, "-bios.bin.lz4", "lz4", &["-1", "-c"], image, &mut names);
        } else {
            eprintln!("release_archives: warning: BIOS image not found: {}", image.display());
        }
    }

    println!("==> Writing checksum manifests");
    write_checksums(&opts.out, &names, "sha256sum", "SHA256SUMS");
    write_checksums(&opts.out, &names, "b2sum", "B2SUMS");
    write_checksums(&opts.out, &names, "b3sum", "B3SUMS");

    if let Some(ref tool) = opts.manifest_tool {
        if tool.is_file() {
            let tool_s = tool.to_string_lossy().into_owned();
            let refs: Vec<&str> = names.iter().map(|s| s.as_str()).collect();
            if let Some(text) = capture(&tool_s, &refs, Some(&opts.out)) {
                let path = opts.out.join("MANIFEST.tsv");
                fs::write(&path, text)
                    .unwrap_or_else(|e| fail(format!("{}: {}", path.display(), e)));
                println!("  wrote MANIFEST.tsv");
            }
        }
    }

    let _ = fs::remove_dir_all(&tmp);
    println!("==> Done: {} archive(s) in {}", names.len(), opts.out.display());
}

fn shell_quote(s: &str) -> String {
    format!("'{}'", s.replace('\'', "'\\''"))
}
