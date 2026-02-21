# osu-split

osu-split 是一个用于快速获取 osu!mania 段位合谱中单曲物量的工具。

## 用法

### 分析物量和休息时段

```bash
osu-split xxx.osu
```

此命令会分析指定谱面的物量分布和休息时段。

**提示**：在以下命令后添加 `-ln` 选项，可以显示长条（LN）物量。

### 将谱面按最长休息时段分割为 N 个单曲

```bash
osu-split xxx.osu N
```

此命令根据谱面中最长的 N-1 个休息时段，将谱面分割为 N 个单曲。

如需显示 LN 物量，可加上 `-ln` 选项：

```bash
osu-split xxx.osu N -ln
```

### 按指定的休息时段分割谱面

```bash
osu-split xxx.osu -x,y,z,...
```

此命令根据指定的休息时段序号（例如第 x、y、z 个休息时段）来分割谱面。序号从 1 开始计数。

同样，可以添加 `-ln` 选项以显示 LN 物量：

```bash
osu-split xxx.osu -x,y,z,... -ln
```
