import sys
import os
import subprocess
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon
import numpy as np

def read_input(filename):
    if not os.path.exists(filename): return None
    with open(filename, 'r') as f:
        lines = f.read().split()
        
    if not lines: return None
    
    idx = 0
    try:
        T = int(lines[idx]); idx+=1
        cases = []
        for _ in range(T):
            v0 = int(lines[idx]); idx+=1
            outer = []
            for _ in range(v0):
                outer.append((float(lines[idx]), float(lines[idx+1])))
                idx += 2
                
            h = int(lines[idx]); idx+=1
            holes = []
            for _ in range(h):
                vi = int(lines[idx]); idx+=1
                hole = []
                for _ in range(vi):
                    hole.append((float(lines[idx]), float(lines[idx+1])))
                    idx += 2
                holes.append(hole)
                
            cases.append({'outer': outer, 'holes': holes})
        return cases
    except (ValueError, IndexError):
        return None

def read_output(filename):
    if not os.path.exists(filename): return None
    with open(filename, 'r') as f:
        lines = f.read().split()
        
    if not lines: return None
    
    idx = 0
    cases_out = []
    
    while idx < len(lines):
        try:
            num_tri = int(lines[idx]); idx+=1
            triangles = []
            for _ in range(num_tri):
                t = (
                    (float(lines[idx]), float(lines[idx+1])),
                    (float(lines[idx+2]), float(lines[idx+3])),
                    (float(lines[idx+4]), float(lines[idx+5]))
                )
                idx+=6
                triangles.append(t)
                
            num_guards = int(lines[idx]); idx+=1
            guards = []
            for _ in range(num_guards):
                guards.append((float(lines[idx]), float(lines[idx+1])))
                idx+=2
                
            cases_out.append({'triangles': triangles, 'guards': guards})
        except (ValueError, IndexError):
            break
            
    return cases_out

def plot_case(in_case, out_case, case_id, save_path):
    plt.figure(figsize=(10, 10))

    for tri in out_case['triangles']:
        polygon = Polygon(tri, closed=True, facecolor='lightblue', edgecolor='blue', alpha=0.5, linewidth=1)
        plt.gca().add_patch(polygon)

    for hole in in_case['holes']:
        polygon = Polygon(hole, closed=True, facecolor='white', edgecolor='black', linewidth=2, hatch='///')
        plt.gca().add_patch(polygon)

    outer = list(in_case['outer'])
    outer.append(outer[0])
    xs, ys = zip(*outer)
    plt.plot(xs, ys, color='black', linewidth=2)

    if out_case['guards']:
        g_xs, g_ys = zip(*out_case['guards'])
        plt.scatter(g_xs, g_ys, color='red', s=100, marker='*', zorder=5, label='Guards')
    
    plt.title(f"Case {case_id}: Triangulation & Guards")
    plt.axis('equal')
    plt.legend()
    plt.savefig(save_path)
    plt.close()

def run_single(input_file, output_file, plot_prefix):
    in_cases = read_input(input_file)
    out_cases = read_output(output_file)
    if not in_cases or not out_cases:
        print(f"Error reading {input_file} or {output_file}")
        return

    num_cases = min(len(in_cases), len(out_cases))
    for i in range(num_cases):
        save_path = f"{plot_prefix}_{i+1}.png"
        plot_case(in_cases[i], out_cases[i], i+1, save_path)
        print(f"Saved plot to {save_path}")

def run_all():
    test_dir = 'tests'
    output_dir = 'out'
    plot_dir = 'plots'
    exe = './gallery_guard.exe'
    
    if not os.path.exists(output_dir): os.makedirs(output_dir)
    if not os.path.exists(plot_dir): os.makedirs(plot_dir)

    test_files = [f for f in os.listdir(test_dir) if f.endswith('.txt') and not f.endswith('_out.txt') and f != 'output_log.txt' and f != 'stderr.txt']
    
    for f in test_files:
        test_path = os.path.join(test_dir, f)
        out_path = os.path.join(output_dir, f)
        print(f"Processing {f}...")

        try:
            with open(test_path, 'r') as stdin_f:
                with open(out_path, 'w') as stdout_f:
                    subprocess.run([exe], stdin=stdin_f, stdout=stdout_f, check=True)
        except Exception as e:
            print(f"Error running engine on {f}: {e}")
            continue

        in_cases = read_input(test_path)
        out_cases = read_output(out_path)
        if in_cases and out_cases:
            num_cases = min(len(in_cases), len(out_cases))
            for i in range(num_cases):
                plot_name = f"{os.path.splitext(f)[0]}_case_{i+1}.png"
                plot_path = os.path.join(plot_dir, plot_name)
                plot_case(in_cases[i], out_cases[i], i+1, plot_path)
                print(f"  Generated {plot_name}")

if __name__ == '__main__':
    if len(sys.argv) == 1 or sys.argv[1] == '--all':
        run_all()
    elif len(sys.argv) == 2:
        input_file = sys.argv[1]
        output_file = "output.txt"
        plot_prefix = "output_case_"
        run_single(input_file, output_file, plot_prefix)
    elif len(sys.argv) >= 3:
        input_file = sys.argv[1]
        output_file = sys.argv[2]
        plot_prefix = sys.argv[3] if len(sys.argv) > 3 else "output_case_"
        run_single(input_file, output_file, plot_prefix)
    else:
        print("Usage:")
        print("  python plot.py --all")
        print("  python plot.py <input.txt> <output.txt> [output_prefix]")
