import subprocess

def demangle(name):
    try:
        output = subprocess.check_output(['c++filt', name], text=True).strip()
        return output
    except subprocess.CalledProcessError:
        return name

with open("proccount.out", "r") as fin, open("proccount_demangled.out", "w") as fout:
    # 写表头
    fout.write(f"{'Procedure':60} {'DemangledProcedure':60} {'Image':35} {'Address':18} {'Calls':>8} {'Instructions':>12}\n")
    
    for line in fin:
        parts = line.strip().split()
        if len(parts) < 5 or parts[0] == "Procedure":
            continue

        procedure = parts[0]
        image = parts[1]
        address = parts[2]
        calls = parts[3]
        instructions = parts[4]
        demangled = demangle(procedure)

        fout.write(f"{procedure:60} {demangled:60} {image:35} {address:18} {calls:>8} {instructions:>12}\n")

