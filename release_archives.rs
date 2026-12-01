// release_archives.rs - multi-format release archive builder for Chicago-95.
//
// This is deliberately std-only so it can be compiled with plain `rustc`:
//
//   rustc --edition 2021 -O -o release_archives release_archives.rs
//
// It takes an already-staged bundle directory and emits the same payload in
// every compression format the project ships, plus SHA-256 / BLAKE2b / BLAKE3
// checksum files and a manifest produced by the companion C tool.

use std::env;
use std::fs::{self, File};
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

fn fail(msg: impl std::fmt::Display) -> ! {
    eprintln!("release_archives: {}", msg);
    std::process::exit(1);
}

fn shell_quote(s: &str) -> String {
    format!("'{}'", s.replace('\'', "'\\''"))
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

fn compress(input: &Path, output: &Path, program: &str, args: &[&str]) {
    let file = File::create(output)
        .unwrap_or_else(|e| fail(format!("{}: {}", output.display(), e)));
    let input_s = input.to_string_lossy();
    println!(
        "  + {} {} -> {}",
        program,
        args.join(" "),
        output.file_name().unwrap_or_default().to_string_lossy()
    );
    let mut cmd = Command::new(program);
    cmd.args(args).arg(input_s.as_ref()).stdout(Stdio::from(file));
    match cmd.status() {
        Ok(status) if status.success() => (),
        Ok(status) => fail(format!("{} exited with {}", program, status)),
        Err(e) => fail(format!("{}: {}", program, e)),
    }
    let size = fs::metadata(output).map(|m| m.len()).unwrap_or(0);
    println!(
        "    {:>12} bytes  {}",
        size,
        output.file_name().unwrap_or_default().to_string_lossy()
    );
}

fn emit_archive(
    out_dir: &Path,
    base: &str,
    suffix: &str,
    program: &str,
    args: &[&str],
    input: &Path,
) -> String {
    let out_path = out_dir.join(format!("{}{}", base, suffix));
    compress(input, &out_path, program, args);
    out_path.file_name().unwrap_or_default().to_string_lossy().into_owned()
}

fn write_checksums(out_dir: &Path, names: &[String], program: &str, dest: &str) {
    let refs: Vec<&str> = names.iter().map(|s| s.as_str()).collect();
    let text = match capture(program, &refs, Some(out_dir)) {
        Some(text) => text,
        None => return,
    };
    let path = out_dir.join(dest);
    fs::write(&path, text)
        .unwrap_or_else(|e| fail(format!("{}: {}", path.display(), e)));
    println!("  wrote {}", dest);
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
        shell_quote(&opts.bundle.to_string_lossy()),
        shell_quote(&cpio.to_string_lossy())
    );
    run("sh", &["-c", &cpio_cmd], None);

    let mut names: Vec<String> = Vec::new();

    println!("==> Compressing bundle into release formats");
    names.push(emit_archive(&opts.out, &opts.name, ".tar.zst", "zstd", &["-q", "-T0", "-12", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.fast.zst", "zstd", &["-q", "-T0", "-1", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.xz", "xz", &["-T0", "-9", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.fast.xz", "xz", &["-T0", "-0", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.gz", "gzip", &["-9", "-n", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.bz2", "bzip2", &["-9", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".tar.lz4", "lz4", &["-9", "-c"], &tar));
    names.push(emit_archive(&opts.out, &opts.name, ".cpio.zst", "zstd", &["-q", "-T0", "-12", "-c"], &cpio));

    let sevenz = opts.out.join(format!("{}.7z", opts.name));
    let sevenz_s = sevenz.to_string_lossy().into_owned();
    run("7z", &["a", "-t7z", "-mx=9", "-m0=LZMA2", "-y", sevenz_s.as_str(), tar_s.as_str()], None);
    names.push(sevenz.file_name().unwrap_or_default().to_string_lossy().into_owned());

    if let Some(ref image) = opts.bios_image {
        if image.is_file() {
            println!("==> Compressing standalone 1 GB BIOS image");
            names.push(emit_archive(&opts.out, &opts.name, "-bios.bin.zst", "zstd", &["-q", "-T0", "-3", "-c"], image));
            names.push(emit_archive(&opts.out, &opts.name, "-bios.bin.xz", "xz", &["-T0", "-1", "-c"], image));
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
            let args: Vec<String> = names.clone();
            let tool_s = tool.to_string_lossy().into_owned();
            let refs: Vec<&str> = args.iter().map(|s| s.as_str()).collect();
            let text = capture(&tool_s, &refs, Some(&opts.out));
            if let Some(text) = text {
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
