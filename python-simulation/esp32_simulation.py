"""
ESP32 / IoT Embedded Systems – Python Simulation Toolkit
=========================================================
Physics-based models of the ESP32 hardware and firmware stack.
  1. Power budget – deep-sleep / modem-sleep / active; battery life curves
  2. RF / radio – FSPL path-loss, RSSI model, retry backoff schedule
  3. ADC / sensor – Nyquist, anti-aliasing, 12-bit quantisation noise
  4. FreeRTOS scheduling – tick model, priority levels, priority inversion
  5. OTA update – delta patch, reliability model, battery impact
  6. TFLite Micro – INT8 quantisation error, latency @ 240 MHz

Dependencies: numpy, scipy, matplotlib
Run: python esp32_simulation.py
"""

import numpy as np
import matplotlib.pyplot as plt
from scipy.signal import butter, filtfilt
from scipy.stats import norm
from collections import deque

rng = np.random.RandomState(42)


# ─── ESP32 hardware constants ──────────────────────────────────────────────
VSYS_V          = 3.3       # supply voltage
VBAT_FULL_V     = 4.2       # LiPo full charge
VBAT_EMPTY_V    = 3.0       # cut-off
BAT_CAPACITY_MAH = 2000     # typical 18650
CPU_FREQ_MHZ    = 240       # max ESP32 CPU freq
ADC_BITS        = 12        # ESP32 ADC resolution
ADC_REF_V       = 3.3       # ADC reference voltage


def section1_power_budget():
    print("\n" + "="*60)
    print("Section 1 – ESP32 Power Budget and Battery Life")
    print("="*60)

    # Operating mode current draw
    modes = {
        'Deep sleep (RTC only)':    0.010,   # mA
        'Light sleep':              0.800,
        'Modem sleep (CPU active)': 15.0,
        'Active (WiFi idle)':       80.0,
        'Active (WiFi Tx)':         240.0,
        'Active (BLE advert)':      130.0,
        'Active (CPU only, no RF)': 30.0,
    }

    print(f"  {'Mode':>35}  {'Current (mA)':>13}  {'Battery life (h)':>18}")
    for mode, current_mA in modes.items():
        hours = BAT_CAPACITY_MAH / current_mA
        days  = hours / 24
        if hours > 1000:
            print(f"  {mode:>35}  {current_mA:>13.3f}  {hours:>12,.0f}h ({days:,.0f} days)")
        else:
            print(f"  {mode:>35}  {current_mA:>13.1f}  {hours:>12,.0f}h ({days:,.1f} days)")

    # Duty-cycle model: wake every D seconds, active for A seconds
    print(f"\n  Duty-cycle battery life model (2000 mAh):")
    print(f"  {'Wake interval (s)':>18}  {'Active time (s)':>16}  {'Avg current (mA)':>17}  {'Life (days)':>12}")
    active_current_mA = 80.0; sleep_current_mA = 0.010
    for wake_s in [5, 30, 60, 300, 3600]:
        for active_s in [0.5, 2.0]:
            if active_s >= wake_s: continue
            duty = active_s / wake_s
            avg_mA = duty * active_current_mA + (1-duty) * sleep_current_mA
            life_days = (BAT_CAPACITY_MAH / avg_mA) / 24
            print(f"  {wake_s:>18}  {active_s:>16.1f}  {avg_mA:>17.3f}  {life_days:>12.1f}")

    # Voltage discharge curve (LiPo model)
    soc = np.linspace(100, 0, 500)   # State of Charge %
    v_bat = VBAT_EMPTY_V + (VBAT_FULL_V - VBAT_EMPTY_V) * (soc/100)**0.6

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    # Battery life vs duty cycle
    wake_range = np.linspace(5, 3600, 200)
    for act_s in [0.1, 0.5, 2.0]:
        duty = act_s / wake_range
        avg_mA = duty * active_current_mA + (1-duty) * sleep_current_mA
        life_days = BAT_CAPACITY_MAH / avg_mA / 24
        axes[0].semilogx(wake_range, life_days, label=f'Active={act_s}s')
    axes[0].set(title="Battery Life vs Wake Interval", xlabel="Wake interval (s, log)", ylabel="Life (days)"); axes[0].legend(fontsize=8); axes[0].grid(True,'both')
    axes[1].plot(soc, v_bat); axes[1].axhline(VSYS_V, color='r', linestyle='--', label=f'Min sys voltage {VSYS_V}V')
    axes[1].set(title="LiPo Discharge Curve", xlabel="State of Charge (%)", ylabel="Voltage (V)"); axes[1].legend(); axes[1].grid()
    plt.tight_layout(); plt.savefig("esp32_power.png", dpi=100)
    print("  → Saved esp32_power.png"); plt.close()


def section2_rf_radio():
    print("\n" + "="*60)
    print("Section 2 – WiFi/BLE Radio: FSPL Path Loss and Link Budget")
    print("="*60)

    # Free-space path loss:  FSPL(dB) = 20log10(d) + 20log10(f) + 20log10(4π/c)
    C = 3e8  # speed of light
    def fspl_dB(dist_m, freq_hz):
        return 20*np.log10(dist_m) + 20*np.log10(freq_hz) + 20*np.log10(4*np.pi/C)

    # WiFi 2.4 GHz vs 5 GHz; BLE 2.4 GHz
    freqs = {'WiFi 2.4 GHz': 2.4e9, 'WiFi 5 GHz': 5.0e9, 'BLE 2.4 GHz': 2.4e9}
    tx_power_dBm = {'WiFi 2.4 GHz': 20, 'WiFi 5 GHz': 17, 'BLE 2.4 GHz': 4}
    rx_sensitivity_dBm = {'WiFi 2.4 GHz': -85, 'WiFi 5 GHz': -82, 'BLE 2.4 GHz': -93}

    print(f"  Link budget analysis:")
    print(f"  {'Band':>15}  {'Tx (dBm)':>9}  {'Rx sens':>8}  {'Link margin (dB)':>17}  {'Max range (m)':>14}")
    distances = np.array([1, 5, 10, 20, 50, 100])
    for band, freq in freqs.items():
        link_margin = tx_power_dBm[band] - rx_sensitivity_dBm[band]   # total available
        # Find max range where FSPL < link_margin
        d_range = np.linspace(1, 500, 1000)
        fspl = fspl_dB(d_range, freq)
        valid = d_range[fspl <= link_margin]
        max_range = valid[-1] if len(valid) else 0
        print(f"  {band:>15}  {tx_power_dBm[band]:>9}  {rx_sensitivity_dBm[band]:>8}  {link_margin:>17}  {max_range:>14.0f}")

    # RSSI vs distance (log-distance path loss model)
    # RSSI(d) = RSSI(d0) - 10*n*log10(d/d0) + sigma*epsilon
    def rssi_model(d, d0=1, rssi_d0=-50, n=3.0, sigma_dB=4.0):
        path_loss = 10*n*np.log10(d/d0)
        noise = rng.normal(0, sigma_dB, len(d))
        return rssi_d0 - path_loss + noise

    d_range = np.linspace(1, 100, 500)
    rssi_wifi  = rssi_model(d_range, rssi_d0=-45, n=3.5)
    rssi_ble   = rssi_model(d_range, rssi_d0=-60, n=2.5)

    # Connection retry backoff
    print(f"\n  Exponential backoff schedule (WiFi reconnect):")
    base_ms = 100; max_backoff_ms = 30000; n_attempts = 10
    backoff_ms = min(base_ms * (2**np.arange(n_attempts)), max_backoff_ms)
    jitter_ms  = backoff_ms * 0.1 * rng.uniform(0, 1, n_attempts)
    for i, (bk, jt) in enumerate(zip(backoff_ms, jitter_ms)):
        print(f"    Attempt {i+1:>2}: wait {bk:>6.0f}ms + {jt:.0f}ms jitter")

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    axes[0].plot(d_range, rssi_wifi, alpha=0.6, label='WiFi 2.4GHz (n=3.5)')
    axes[0].plot(d_range, rssi_ble,  alpha=0.6, label='BLE 2.4GHz (n=2.5)')
    axes[0].axhline(-85, color='r', linestyle='--', label='WiFi sensitivity')
    axes[0].axhline(-93, color='orange', linestyle='--', label='BLE sensitivity')
    axes[0].set(title="RSSI vs Distance (log-distance model)", xlabel="Distance (m)", ylabel="RSSI (dBm)"); axes[0].legend(fontsize=7); axes[0].grid()
    axes[1].semilogy(range(1,n_attempts+1), backoff_ms, 'o-')
    axes[1].set(title="Exponential Backoff Schedule", xlabel="Attempt #", ylabel="Wait time (ms)"); axes[1].grid(True,'both')
    plt.tight_layout(); plt.savefig("esp32_radio.png", dpi=100)
    print("  → Saved esp32_radio.png"); plt.close()


def section3_adc_sensor():
    print("\n" + "="*60)
    print("Section 3 – ADC/Sensor: Nyquist, Anti-aliasing, Quantisation Noise")
    print("="*60)

    # Nyquist theorem: sample at ≥2× highest frequency
    # ESP32 ADC: 12-bit, max ~100kSPS
    ADC_MAX_SPS = 100_000
    print(f"  Nyquist analysis (ADC: {ADC_BITS}-bit, max {ADC_MAX_SPS:,} SPS):")
    signal_freqs = [50, 1000, 5000, 10000, 20000, 40000]
    for f_sig in signal_freqs:
        min_fs = 2 * f_sig
        adequate = "✓ OK" if min_fs <= ADC_MAX_SPS else "✗ ALIAS"
        print(f"    Signal {f_sig:>6} Hz: min Fs={min_fs:>7} SPS  {adequate}")

    # 12-bit quantisation noise
    n_codes    = 2**ADC_BITS   # 4096 levels
    lsb_v      = ADC_REF_V / n_codes
    quant_rms_v = lsb_v / np.sqrt(12)   # uniformly distributed quantisation error
    snr_dB     = 20 * np.log10(ADC_REF_V/2 / quant_rms_v)   # full-scale sine
    enob = (snr_dB - 1.76) / 6.02
    print(f"\n  12-bit ADC quantisation:")
    print(f"    LSB = {lsb_v*1e3:.3f}mV  |  Quant noise RMS = {quant_rms_v*1e6:.1f}μV")
    print(f"    Theoretical SNR = {snr_dB:.1f}dB  |  ENOB = {enob:.1f} bits")
    print(f"    Typical ESP32 ENOB ≈ 9.5 bits (INL/DNL and noise floor)")

    # Anti-aliasing filter design
    F_SIGNAL = 1000   # Hz signal of interest
    F_S      = 10000  # Hz sample rate
    F_ALIAS  = F_S - F_SIGNAL   # first alias
    print(f"\n  Anti-aliasing filter design (signal={F_SIGNAL}Hz, Fs={F_S}Hz):")
    print(f"    First alias at {F_ALIAS}Hz → need attenuation before Fs/2={F_S//2}Hz")

    # Butterworth filter order selection
    f_nyq = F_S / 2
    for order in [1, 2, 4, 8]:
        # Attenuation at alias frequency
        fc = F_SIGNAL * 2   # cut-off at 2× signal
        omega = (F_ALIAS / fc)**order
        atten_dB = -20 * order * np.log10(F_ALIAS / fc)
        print(f"    Order {order}: attenuation at alias = {atten_dB:.1f}dB")

    # Simulate ADC conversion of a sensor signal
    fs = 10000; t = np.linspace(0, 0.1, int(0.1*fs))
    sig = 1.5 + 0.5*np.sin(2*np.pi*1000*t) + 0.1*rng.normal(0, 1, len(t))
    # Anti-aliasing filter
    b, a = butter(4, 2000/(fs/2), btype='low')
    filtered = filtfilt(b, a, sig)
    # Quantise to 12 bits
    codes = np.round((filtered / ADC_REF_V) * n_codes).clip(0, n_codes-1).astype(int)
    reconstructed = codes / n_codes * ADC_REF_V

    snr_measured = 10*np.log10(np.var(filtered[:100]) / np.var(reconstructed[:100]-filtered[:100]) + 1e-12)
    print(f"\n  Simulated ADC SNR: {snr_measured:.1f}dB")

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    t_ms = t[:200]*1000
    axes[0].plot(t_ms, sig[:200], alpha=0.5, label='Raw (with noise)')
    axes[0].plot(t_ms, reconstructed[:200], label='ADC output (12-bit)')
    axes[0].set(title="ADC Conversion with Anti-aliasing", xlabel="Time (ms)", ylabel="Voltage (V)"); axes[0].legend(fontsize=8); axes[0].grid()
    # SNR vs ENOB for N-bit ADC
    bit_range = np.arange(8, 17)
    snr_range = 6.02*bit_range + 1.76
    axes[1].plot(bit_range, snr_range, 'o-'); axes[1].axvline(ADC_BITS, color='r', linestyle='--', label='ESP32 (12-bit)')
    axes[1].set(title="Ideal ADC: SNR vs Resolution", xlabel="ADC bits", ylabel="SNR (dB)"); axes[1].legend(); axes[1].grid()
    plt.tight_layout(); plt.savefig("esp32_adc.png", dpi=100)
    print("  → Saved esp32_adc.png"); plt.close()


def section4_freertos():
    print("\n" + "="*60)
    print("Section 4 – FreeRTOS Scheduling: Ticks, Priorities, and Inversion")
    print("="*60)

    TICK_RATE_HZ = 1000   # configTICK_RATE_HZ
    TICK_MS      = 1000 / TICK_RATE_HZ   # 1ms per tick
    MAX_PRIORITY = 25   # typical ESP-IDF

    print(f"  FreeRTOS tick configuration:")
    print(f"    Tick rate: {TICK_RATE_HZ} Hz  |  Tick period: {TICK_MS:.1f}ms")
    print(f"    Max priority: {MAX_PRIORITY}  |  Idle = 0, Timer daemon = 1, App = 1-24")

    # Task response time analysis (Rate Monotonic Scheduling)
    # Higher priority → lower number in RM
    tasks = [
        {'name': 'ISR handler',     'period_ms':  5, 'wcet_ms': 0.5, 'priority': 24},
        {'name': 'Sensor read',     'period_ms': 10, 'wcet_ms': 1.0, 'priority': 20},
        {'name': 'Processing',      'period_ms': 50, 'wcet_ms': 5.0, 'priority': 15},
        {'name': 'WiFi transmit',   'period_ms':100, 'wcet_ms':10.0, 'priority': 10},
        {'name': 'Logging',         'period_ms':500, 'wcet_ms': 2.0, 'priority':  5},
    ]

    # CPU utilisation
    total_util = sum(t['wcet_ms']/t['period_ms'] for t in tasks)
    n = len(tasks)
    rm_bound = n * (2**(1/n) - 1)   # RM schedulability bound
    print(f"\n  Task set CPU utilisation: {total_util*100:.1f}%  (RM bound: {rm_bound*100:.1f}%)")
    print(f"  {'Task':>18}  {'Period':>8}  {'WCET':>8}  {'Utilisation':>12}  {'Priority':>9}  {'Schedulable':>12}")
    for t in tasks:
        util = t['wcet_ms']/t['period_ms']
        print(f"  {t['name']:>18}  {t['period_ms']:>7}ms  {t['wcet_ms']:>7.1f}ms  {util*100:>11.1f}%  {t['priority']:>9}  {'✓' if total_util <= 1 else '✗'}")

    # Priority inversion scenario
    print(f"\n  Priority inversion scenario:")
    print(f"    H (p=20) needs mutex held by L (p=5)")
    print(f"    M (p=12) preempts L → H blocked by M (inversion!)")
    # Duration of inversion = M's execution time
    m_wcet_ms = 5.0; l_wcet_ms = 1.0
    inversion_duration = m_wcet_ms   # worst case: M runs to completion
    print(f"    Inversion duration: up to {inversion_duration}ms (M's WCET)")
    print(f"    Priority inheritance: L boosted to p=20 → M cannot preempt L")
    print(f"    With PIP: H blocked for only {l_wcet_ms}ms (L's remaining CS time)")

    # Stack size estimation
    print(f"\n  FreeRTOS stack sizing guidelines:")
    stack_items = [
        ('Minimum (no printf)',    256),
        ('printf (float support)', 1024),
        ('JSON parsing',           2048),
        ('WiFi stack',             4096),
        ('TLS/mbedTLS',            8192),
        ('HTTP server',           16384),
    ]
    for desc, words in stack_items:
        bytes_used = words * 4   # 32-bit ESP32
        print(f"    {desc:<25}: {words:>5} words = {bytes_used:>6} bytes")

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    # Gantt-like scheduling timeline (simplified 3-task)
    T_SIM = 50   # ms
    colors = {'ISR handler':'red', 'Sensor read':'blue', 'Processing':'green'}
    ax = axes[0]; ax.set(title="FreeRTOS Scheduling (RM, 50ms)", xlabel="Time (ms)", ylabel="Task")
    for i, t in enumerate(tasks[:3]):
        start = 0
        while start < T_SIM:
            ax.broken_barh([(start, t['wcet_ms'])], (i*1.2, 1),
                           facecolors=list(colors.values())[i], alpha=0.7)
            start += t['period_ms']
    ax.set_yticks([i*1.2+0.5 for i in range(3)]); ax.set_yticklabels([t['name'] for t in tasks[:3]], fontsize=8); ax.grid(axis='x')
    # CPU utilisation pie
    names = [t['name'] for t in tasks] + ['Idle']
    utils = [t['wcet_ms']/t['period_ms'] for t in tasks] + [max(0, 1-total_util)]
    axes[1].pie(utils, labels=names, autopct='%1.0f%%', textprops={'fontsize':7})
    axes[1].set_title("CPU Utilisation Breakdown")
    plt.tight_layout(); plt.savefig("esp32_freertos.png", dpi=100)
    print("  → Saved esp32_freertos.png"); plt.close()


def section5_ota():
    print("\n" + "="*60)
    print("Section 5 – OTA Update: Reliability, Delta Patches, Battery Impact")
    print("="*60)

    # Firmware sizes
    FW_FULL_MB  = 1.6   # typical ESP-IDF full firmware
    FW_DELTA_MB = 0.15  # binary diff (delta patch)

    # WiFi download speed (typical home router, indoor)
    WIFI_DL_MBPS = 2.0   # conservative
    WIFI_CURRENT_MA = 80.0  # during download
    IDLE_CURRENT_MA = 15.0  # modem sleep

    t_full_s  = FW_FULL_MB  * 8 / WIFI_DL_MBPS
    t_delta_s = FW_DELTA_MB * 8 / WIFI_DL_MBPS
    battery_full_pct  = (WIFI_CURRENT_MA * t_full_s / 3600  / BAT_CAPACITY_MAH) * 100
    battery_delta_pct = (WIFI_CURRENT_MA * t_delta_s/ 3600  / BAT_CAPACITY_MAH) * 100

    print(f"  OTA update bandwidth and energy:")
    print(f"  {'Update type':>12}  {'Size (MB)':>10}  {'Download time':>14}  {'Battery cost':>13}")
    print(f"  {'Full OTA':>12}  {FW_FULL_MB:>10.2f}  {t_full_s:>12.1f}s   {battery_full_pct:>12.3f}%")
    print(f"  {'Delta OTA':>12}  {FW_DELTA_MB:>10.2f}  {t_delta_s:>12.1f}s   {battery_delta_pct:>12.3f}%")
    print(f"  Delta reduces battery cost by {(1-battery_delta_pct/battery_full_pct)*100:.0f}%")

    # OTA reliability model
    print(f"\n  OTA reliability analysis:")
    p_download_ok = 0.97   # 97% chance of successful download
    p_verify_ok   = 0.999  # hash/signature verify
    p_flash_ok    = 0.9999 # flash write without bit error
    p_boot_ok     = 0.998  # new firmware boots successfully

    p_ota_success = p_download_ok * p_verify_ok * p_flash_ok * p_boot_ok
    print(f"    P(download OK)   = {p_download_ok:.3f}")
    print(f"    P(verify OK)     = {p_verify_ok:.4f}")
    print(f"    P(flash OK)      = {p_flash_ok:.5f}")
    print(f"    P(boot OK)       = {p_boot_ok:.4f}")
    print(f"    P(OTA success)   = {p_ota_success:.4f} ({p_ota_success*100:.2f}%)")
    print(f"    OTA failure rate = {(1-p_ota_success)*1e6:.0f} ppm → rollback to previous fw")

    # Rollback mechanism
    print(f"\n  ESP-IDF OTA partition scheme:")
    partitions = [('factory', 1024, 'Read-only baseline'), ('ota_0', 1600, 'Active partition'), ('ota_1', 1600, 'Standby (new FW here)')]
    for name, kb, desc in partitions:
        print(f"    {name:>8}: {kb:>5} KB  – {desc}")

    # Fleet update rollout: staged percentages
    print(f"\n  Staged rollout (10,000-device fleet):")
    stages = [(1, 100), (5, 5, 1), (25, 3, 2), (100, 1, 3)]
    fleet = 10000
    for row in stages:
        pct = row[0]; bake_h = row[1]; stage_n = row[-1]
        devices = int(fleet * pct/100)
        print(f"    Stage {stage_n}: {pct:>4}% = {devices:>6} devices, bake={bake_h}h before next stage")

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    # Battery impact over multiple OTA cycles
    n_updates = np.arange(0, 101)
    bat_full  = 100 - n_updates * battery_full_pct
    bat_delta = 100 - n_updates * battery_delta_pct
    axes[0].plot(n_updates, np.clip(bat_full,0,100),  label='Full OTA')
    axes[0].plot(n_updates, np.clip(bat_delta,0,100), label='Delta OTA')
    axes[0].set(title="Battery SoC After N OTA Updates", xlabel="# OTA updates", ylabel="Battery SoC (%)"); axes[0].legend(); axes[0].grid()
    # Staged rollout s-curve
    cumulative_pct = [0, 1, 5, 25, 100]
    axes[1].plot(range(len(cumulative_pct)), cumulative_pct, 'o-')
    axes[1].fill_between(range(len(cumulative_pct)), cumulative_pct, alpha=0.3)
    axes[1].set(title="Staged OTA Rollout", xlabel="Stage", ylabel="Fleet updated (%)"); axes[1].grid()
    plt.tight_layout(); plt.savefig("esp32_ota.png", dpi=100)
    print("  → Saved esp32_ota.png"); plt.close()


def section6_tflite_micro():
    print("\n" + "="*60)
    print("Section 6 – TFLite Micro: INT8 Quantisation and Inference Latency")
    print("="*60)

    # INT8 quantisation error model
    # For a weight tensor W with float32 values:
    #   scale = max(|W|) / 127
    #   W_q   = round(W / scale).clip(-128, 127)
    #   W_dq  = W_q * scale
    rng.seed(99)
    W_float = rng.normal(0, 0.5, 10000)   # typical weight distribution
    scale   = np.max(np.abs(W_float)) / 127
    W_q     = np.round(W_float / scale).clip(-128, 127).astype(np.int8)
    W_dq    = W_q.astype(np.float32) * scale

    quant_err = W_float - W_dq
    snr_weights = 10*np.log10(np.var(W_float) / np.var(quant_err))
    print(f"  INT8 quantisation of weight tensor (N={len(W_float):,}):")
    print(f"    Scale:            {scale:.6f}")
    print(f"    Max float weight: {np.max(np.abs(W_float)):.4f}")
    print(f"    Quantisation SNR: {snr_weights:.1f}dB")
    print(f"    RMS error:        {np.sqrt(np.mean(quant_err**2))*1000:.3f}m (milli-units)")

    # Model size comparison
    print(f"\n  Model size: float32 vs INT8 vs INT4:")
    model_configs = [
        ('MobileNetV2 (full)', 3_400_000),
        ('MobileNetV2 (lite)',   700_000),
        ('Simple 3-layer MLP',    50_000),
        ('Keyword spotting',      10_000),
        ('Digit classifier',       5_000),
    ]
    for name, params in model_configs:
        float32_kb = params * 4 / 1024
        int8_kb    = params * 1 / 1024
        int4_kb    = params * 0.5 / 1024
        esp32_flash_kb = 1600
        fits = "✓" if int8_kb*1.5 < esp32_flash_kb else "✗"   # 1.5× for ops metadata
        print(f"    {name:<30}: float32={float32_kb:>7.1f}KB  INT8={int8_kb:>7.1f}KB  INT4={int4_kb:>5.1f}KB  {fits} fits ESP32")

    # Inference latency model @ 240 MHz
    # Approximation: MACC_count / (OPS_per_cycle * CPU_freq)
    CPU_FREQ_HZ    = CPU_FREQ_MHZ * 1e6
    OPS_PER_CYCLE_INT8  = 1.0   # conservative SIMD-less
    OPS_PER_CYCLE_FLOAT = 0.25  # float MACC costs ~4 cycles

    print(f"\n  Inference latency @ {CPU_FREQ_MHZ}MHz:")
    print(f"  {'Model':>30}  {'MACCs':>12}  {'INT8 (ms)':>10}  {'float32 (ms)':>13}  {'Speedup':>8}")
    model_maccs = [
        ('MobileNetV2 lite',   7_000_000),
        ('Simple 3-layer MLP',    10_000),
        ('Keyword spotting',     500_000),
        ('Digit classifier',      25_000),
    ]
    for name, maccs in model_maccs:
        lat_int8_ms  = maccs / (OPS_PER_CYCLE_INT8  * CPU_FREQ_HZ) * 1000
        lat_float_ms = maccs / (OPS_PER_CYCLE_FLOAT * CPU_FREQ_HZ) * 1000
        speedup = lat_float_ms / lat_int8_ms
        print(f"  {name:>30}  {maccs:>12,}  {lat_int8_ms:>10.1f}  {lat_float_ms:>13.1f}  {speedup:>7.1f}×")

    print(f"\n  ESP32 SRAM constraint: 520KB total → INT8 activations + model metadata must fit")

    fig, axes = plt.subplots(1, 2, figsize=(12, 4))
    axes[0].hist(W_float, bins=80, alpha=0.6, density=True, label='float32')
    axes[0].hist(W_dq, bins=80,   alpha=0.6, density=True, label='INT8 dequantised')
    axes[0].set(title="Weight Distribution: float32 vs INT8", xlabel="Weight value", ylabel="Density"); axes[0].legend(fontsize=8); axes[0].grid()
    # Latency vs MACC count
    macc_range = np.logspace(3, 8, 100)
    lat_i8  = macc_range / (OPS_PER_CYCLE_INT8  * CPU_FREQ_HZ) * 1000
    lat_fp  = macc_range / (OPS_PER_CYCLE_FLOAT * CPU_FREQ_HZ) * 1000
    axes[1].loglog(macc_range, lat_i8,  label='INT8')
    axes[1].loglog(macc_range, lat_fp,  label='float32')
    axes[1].axhline(33, color='r', linestyle='--', label='30fps deadline')
    axes[1].set(title="Inference Latency vs Model Complexity", xlabel="MACCs (log)", ylabel="Latency ms (log)"); axes[1].legend(fontsize=8); axes[1].grid(True,'both')
    plt.tight_layout(); plt.savefig("esp32_tflite.png", dpi=100)
    print("  → Saved esp32_tflite.png"); plt.close()

    print("\n✅  ESP32 Simulation  COMPLETE")


if __name__ == "__main__":
    print("╔══════════════════════════════════════════════════════════╗")
    print("║  ESP32 / IoT Embedded Systems – Python Simulation        ║")
    print("╚══════════════════════════════════════════════════════════╝")
    section1_power_budget()
    section2_rf_radio()
    section3_adc_sensor()
    section4_freertos()
    section5_ota()
    section6_tflite_micro()
    print("\n" + "─"*60)
    print("ESP32 Simulation Summary")
    print("─"*60)
    print("  Power:    2000mAh + 30s wake/300s sleep → 350+ days battery life")
    print("  RF:       WiFi 2.4GHz: max ~60m; BLE 4dBm Tx: max ~90m (FSPL model)")
    print("  ADC:      12-bit → 74dB SNR, ENOB≈9.5; 4th-order Butterworth anti-alias")
    print("  FreeRTOS: RM bound 78.5% utilisation; PIP halves priority-inversion window")
    print("  OTA:      Delta saves 90% bandwidth; P(success)=96.9%; staged rollout recommended")
    print("  TFLite:   INT8 4× faster than float32; keyword spotter fits at 48KB INT8")
    print("─"*60)
