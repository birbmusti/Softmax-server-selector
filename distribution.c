#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define MEMORY_SIZE 5

// Ajanýn durumunu tutan veri yapýsý
typedef struct {
    int k_servers;
    double alpha;
    double tau;
    double base_tau;
    double *q_values;
    
    // Öz-deðerlendirme (Self-reflection) için Ring Buffer (Dairesel Kuyruk) hafýza
    double recent_latencies[MEMORY_SIZE];
    int memory_index;
    int memory_count;
} LoadBalancerAgent;

// 1. Ajaný Baþlatma (Constructor alternatifi)
void init_agent(LoadBalancerAgent *agent, int k, double initial_tau, double alpha) {
    agent->k_servers = k;
    agent->tau = initial_tau;
    agent->base_tau = initial_tau;
    agent->alpha = alpha;
    agent->memory_index = 0;
    agent->memory_count = 0;
    
    // Q deðerleri için dinamik bellek tahsisi ve 0.0 ile ilklendirme
    agent->q_values = (double *)malloc(k * sizeof(double));
    for (int i = 0; i < k; i++) {
        agent->q_values[i] = 0.0;
    }
}

// 2. DÜÞÜN (THINK): Softmax olasýlýklarýný hesaplar
void think(LoadBalancerAgent *agent, double *probabilities) {
    double max_q = agent->q_values[0];
    for (int i = 1; i < agent->k_servers; i++) {
        if (agent->q_values[i] > max_q) {
            max_q = agent->q_values[i];
        }
    }

    double sum_exp = 0.0;
    for (int i = 0; i < agent->k_servers; i++) {
        // Taþmayý (overflow) önlemek için max_q çýkarýlýr
        probabilities[i] = exp((agent->q_values[i] - max_q) / agent->tau);
        sum_exp += probabilities[i];
    }

    for (int i = 0; i < agent->k_servers; i++) {
        probabilities[i] /= sum_exp;
    }
}

// 3. HAREKETE GEÇ (ACT): Sunucu seçimi yapar
int act(LoadBalancerAgent *agent) {
    double *probabilities = (double *)malloc(agent->k_servers * sizeof(double));
    think(agent, probabilities);

    // 0.0 ile 1.0 arasýnda rastgele sayý üret
    double random_float = (double)rand() / (double)RAND_MAX;
    double cumulative = 0.0;
    int selected_server = agent->k_servers - 1; // Fallback

    for (int i = 0; i < agent->k_servers; i++) {
        cumulative += probabilities[i];
        if (random_float <= cumulative) {
            selected_server = i;
            break;
        }
    }

    free(probabilities);
    return selected_server;
}

// 4. ÖZ-DEÐERLENDÝRME (REFLECT): Anormallik tespiti ve tau kalibrasyonu
void reflect(LoadBalancerAgent *agent) {
    if (agent->memory_count < MEMORY_SIZE) {
        return; // Yeterli veri yoksa bekle
    }

    double sum = 0.0;
    for (int i = 0; i < MEMORY_SIZE; i++) {
        sum += agent->recent_latencies[i];
    }
    double average_latency = sum / MEMORY_SIZE;

    // Ortalama gecikme 200ms üzerindeyse ajaný keþif moduna al
    if (average_latency > 200.0) {
        agent->tau = agent->base_tau * 2.0;
    } else {
        // Ortam normalse sömürü moduna geri dön
        agent->tau = agent->base_tau;
    }
}

// 5. ALGILA (SENSE): Çevreden gelen sonucu öðrenir
void sense(LoadBalancerAgent *agent, int server_id, double latency_ms) {
    double reward = -latency_ms;
    double current_q = agent->q_values[server_id];
    
    // Q Deðerini güncelle
    agent->q_values[server_id] = current_q + agent->alpha * (reward - current_q);

    // Ring Buffer'a yeni gecikmeyi kaydet (O(1) karmaþýklýk)
    agent->recent_latencies[agent->memory_index] = latency_ms;
    agent->memory_index = (agent->memory_index + 1) % MEMORY_SIZE;
    if (agent->memory_count < MEMORY_SIZE) {
        agent->memory_count++;
    }

    reflect(agent);
}

// Belleði Temizleme
void free_agent(LoadBalancerAgent *agent) {
    free(agent->q_values);
}

// --- Simülasyon Testi ---
int main() {
    // Rastgele sayý üretecini zaman ile besle
    srand(time(NULL));

    LoadBalancerAgent agent;
    init_agent(&agent, 3, 10.0, 0.2);

    printf("--- Agentic Load Balancer Simülasyonu ---\n\n");

    for (int i = 0; i < 10; i++) {
        int selected_server = act(&agent);
        
        // Gecikmeyi (Latency) simüle et
        double simulated_latency;
        if (selected_server == 0) {
            // Sunucu 0 simüle edilmiþ bir darboðaz yaþýyor
            simulated_latency = 250.0 + (rand() % 150); 
        } else {
            // Diðer sunucular normal
            simulated_latency = 50.0 + (rand() % 50);
        }

        printf("Adým %d: Sunucu %d seçildi. Yanýt süresi: %.2f ms\n", i + 1, selected_server, simulated_latency);
        
        sense(&agent, selected_server, simulated_latency);
    }

    printf("\nGüncel Q Deðerleri (Kalite Tahminleri):\n");
    for (int i = 0; i < agent.k_servers; i++) {
        printf("Sunucu %d: %.2f\n", i, agent.q_values[i]);
    }
    printf("Mevcut Sicaklik (Tau) Degeri: %.2f\n", agent.tau);

    free_agent(&agent);
    return 0;
}
