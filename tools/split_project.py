import json
import os
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

from . import ninja_syntax
from .project import EXE, is_windows


@dataclass
class SplitObject:
    name: str
    source: str
    extra_cflags: List[str] = field(default_factory=list)
    progress_category: Optional[str] = None
    completed: bool = False


@dataclass
class SplitTarget:
    name: str
    source: Optional[SplitObject]
    auto: bool


@dataclass
class SplitProjectConfig:
    version: str = ""
    build_dir: Path = Path("build")
    tools_dir: Path = Path("tools")
    src_dir: Path = Path("src")
    cflags: List[str] = field(default_factory=list)
    objects: List[SplitObject] = field(default_factory=list)
    progress_categories: List[Any] = field(default_factory=list)
    objdiff_path: Optional[Path] = None
    objdiff_tag: str = ""
    wrapper: Optional[Path] = None
    wibo_tag: str = ""

    def out_path(self) -> Path:
        return self.build_dir / self.version

    def config_dir(self) -> Path:
        return Path("config") / self.version

    def target_obj_path(self, name: str) -> Path:
        return self.out_path() / "obj" / name

    def base_obj_path(self, obj: SplitObject) -> Path:
        return self.out_path() / "src" / obj.name

    def report_path(self) -> Path:
        return self.out_path() / "report.json"

    def check_objects(self, listed: List[str]) -> None:
        for obj in self.objects:
            if Path(obj.name).stem != Path(obj.source).stem:
                sys.exit(f"{obj.name}: object name must match the stem of {obj.source}")
            if obj.name not in listed:
                sys.exit(f"{obj.name}: not listed in {self.config_dir() / 'splits.txt'}")


class SplitNinja(ninja_syntax.Writer):
    def __init__(self, config: SplitProjectConfig, backend: str) -> None:
        super().__init__(open("build.ninja", "w", encoding="utf-8"))
        self.config = config
        self.backend = Path(os.path.relpath(backend))
        self.configure_script = Path(os.path.relpath(os.path.abspath(sys.argv[0])))
        self.variable("ninja_required_version", "1.3")
        self.newline()
        self.comment("The arguments passed to configure.py, for rerunning it.")
        self.variable("configure_args", sys.argv[1:])
        self.variable("python", f'"{sys.executable}"')
        self.newline()

    def download_rule(self) -> None:
        self.rule(
            name="download_tool",
            command=f"$python {self.config.tools_dir / 'download_tool.py'} $tool $out --tag $tag",
            description="TOOL $out",
        )

    def download(self, output: Path, tool: str, tag: str) -> Path:
        self.build(
            outputs=output,
            rule="download_tool",
            implicit=self.config.tools_dir / "download_tool.py",
            variables={"tool": tool, "tag": tag},
        )
        return output

    def objdiff(self) -> Path:
        if self.config.objdiff_path is not None:
            return self.config.objdiff_path
        output = self.config.out_path() / "tools" / f"objdiff-cli{EXE}"
        return self.download(output, "objdiff-cli", self.config.objdiff_tag)

    def wrapper(self) -> Tuple[str, List[Path]]:
        if is_windows():
            return "", []
        if self.config.wrapper is not None:
            return f"{self.config.wrapper} ", []
        wibo = self.download(self.config.out_path() / "tools" / "wibo", "wibo", self.config.wibo_tag)
        return f"{wibo} ", [wibo]

    def finish(self, objdiff: Path, report_implicit: List[Any], split_script: Path) -> None:
        report = self.config.report_path()
        self.comment("Generate progress report")
        self.rule(name="report", command=f"{objdiff} report generate -o $out", description="REPORT")
        self.build(outputs=report, rule="report", implicit=report_implicit)
        self.rule(
            name="progress",
            command=f"$python {self.configure_script} $configure_args progress",
            description="PROGRESS",
        )
        self.build(
            outputs="progress",
            rule="progress",
            implicit=[report, self.configure_script, self.backend],
        )
        self.newline()
        self.default(["all_source", "all_target"])
        self.newline()
        self.comment("Reconfigure on change")
        self.rule(
            name="configure",
            command=f"$python {self.configure_script} $configure_args",
            generator=True,
            description=f"RUN {self.configure_script}",
        )
        self.build(
            outputs=["build.ninja", "objdiff.json"],
            rule="configure",
            implicit=[
                self.configure_script,
                self.backend,
                self.config.tools_dir / "ninja_syntax.py",
                split_script,
                self.config.config_dir() / "splits.txt",
            ],
        )
        self.close()


def generate_objdiff_config(config: SplitProjectConfig, targets: List[SplitTarget]) -> None:
    units: List[Dict[str, Any]] = []
    for target in targets:
        unit: Dict[str, Any] = {
            "name": f"main/{Path(target.name).with_suffix('')}",
            "target_path": config.target_obj_path(target.name).as_posix(),
        }
        obj = target.source
        if obj is None:
            unit["metadata"] = {"progress_categories": [], "auto_generated": target.auto}
        else:
            unit["base_path"] = config.base_obj_path(obj).as_posix()
            unit["metadata"] = {
                "complete": obj.completed,
                "source_path": str(config.src_dir / obj.source),
                "auto_generated": False,
            }
            if obj.progress_category is not None:
                unit["metadata"]["progress_categories"] = [obj.progress_category]
        units.append(unit)
    objdiff_config: Dict[str, Any] = {
        "min_version": "2.0.0-beta.5",
        "custom_make": "ninja",
        "build_target": False,
        "watch_patterns": ["*.c", "*.cpp", "*.h", "*.hpp", "*.inc", "*.py", "*.txt"],
        "units": units,
        "progress_categories": [{"id": c.id, "name": c.name} for c in config.progress_categories],
    }
    with open("objdiff.json", "w", encoding="utf-8") as out:
        json.dump(objdiff_config, out, indent=2)
