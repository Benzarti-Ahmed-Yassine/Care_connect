import requests
import time
import matplotlib
matplotlib.use('TkAgg')  # Backend Tkinter pour l'affichage interactif
import matplotlib.pyplot as plt
from datetime import datetime
import threading
from threading import Lock
import smtplib
from email.mime.text import MIMEText
import matplotlib.animation as animation
import logging
from tenacity import retry, stop_after_attempt, wait_fixed

# Configurer la journalisation
logging.basicConfig(
    filename="api_monitor.log",
    level=logging.INFO,  # Changed to INFO to log warnings
    format="%(asctime)s - %(levelname)s - %(message)s"
)

# Configuration e-mail
EMAIL_SENDER = "benzartiahmedyassine@gmail.com"
EMAIL_PASSWORD = "pnki pebl sucd gyhm"  # Mot de passe d'application Gmail
EMAIL_RECEIVER = "benzartiahmedyassine@gmail.com"

# Liste des APIs à superviser
APIS = {
    "Model Predict": {
        "url": "https://model-6qpu.onrender.com/predict",
        "method": "POST",
        "payload": {}  # TODO: Update with correct payload (check API docs)
    },
    "Health App": {
        "url": "https://health-50611.web.app",
        "method": "GET"
    },
     "Backend": {"url": "http://localhost:5000", "method": "GET"}  # Uncomment if server is running
}

# Stockage thread-safe des données pour les graphiques
stats_lock = Lock()
stats = {
    api_name: {
        "times": [],
        "response_times": [],
        "status_codes": [],
        "availability": []
    } for api_name in APIS.keys()
}

# Gestion des alertes (cooldown)
alert_cooldown = {
    api_name: 0  # Timestamp de la dernière alerte
    for api_name in APIS.keys()
}
ALERT_COOLDOWN_SECONDS = 300  # 5 minutes

def send_alert_email(api_name, error_message):
    """Envoie une alerte par e-mail avec cooldown"""
    current_time = time.time()
    if current_time - alert_cooldown[api_name] < ALERT_COOLDOWN_SECONDS:
        return  # Skip if within cooldown
    
    subject = f"Alerte API : {api_name}"
    body = f"L'API {api_name} a rencontré un problème :\n{error_message}"
    
    msg = MIMEText(body)
    msg['Subject'] = subject
    msg['From'] = EMAIL_SENDER
    msg['To'] = EMAIL_RECEIVER
    
    try:
        with smtplib.SMTP('smtp.gmail.com', 587) as server:
            server.starttls()
            server.login(EMAIL_SENDER, EMAIL_PASSWORD)
            server.send_message(msg)
        print(f"Alerte envoyée pour {api_name}")
        alert_cooldown[api_name] = current_time
    except Exception as e:
        error_msg = f"Échec de l'envoi d'alerte pour {api_name} : {str(e)}"
        logging.error(error_msg)
        print(error_msg)

@retry(stop=stop_after_attempt(3), wait=wait_fixed(2))
def make_request(url, method, payload=None):
    """Effectue une requête HTTP avec retries"""
    if method == "POST":
        return requests.post(url, timeout=15, json=payload)
    return requests.get(url, timeout=15)

def check_api(api_name, api_info):
    """Vérifie l'état d'une API et enregistre les métriques"""
    url = api_info["url"]
    method = api_info["method"]
    payload = api_info.get("payload")
    
    while True:
        try:
            start_time = time.time()
            response = make_request(url, method, payload)
            response_time = (time.time() - start_time) * 1000  # en ms
            status_code = response.status_code
            is_available = 1 if status_code == 200 else 0
            
            if status_code != 200:
                send_alert_email(api_name, f"Code statut : {status_code}")
            
            if response_time > 2000:  # Log high response times
                logging.warning(f"Réponse lente pour {api_name} : {response_time:.2f}ms")
            
            # Mise à jour des stats
            with stats_lock:
                current_stats = stats[api_name]
                current_stats["times"].append(datetime.now())
                current_stats["response_times"].append(response_time)
                current_stats["status_codes"].append(status_code)
                current_stats["availability"].append(is_available)
                
                # Limiter à 100 points
                if len(current_stats["times"]) > 100:
                    for key in current_stats:
                        current_stats[key].pop(0)
            
            print(f"{api_name} - Status: {status_code}, Response Time: {response_time:.2f}ms")
            
        except requests.RequestException as e:
            error_message = f"Erreur de connexion : {str(e)}"
            send_alert_email(api_name, error_message)
            print(f"{api_name} - Erreur: {str(e)}")
            
            with stats_lock:
                current_stats = stats[api_name]
                current_stats["times"].append(datetime.now())
                current_stats["response_times"].append(0)
                current_stats["status_codes"].append(0)
                current_stats["availability"].append(0)
        
        except Exception as e:
            error_msg = f"Erreur inattendue dans check_api pour {api_name} : {str(e)}"
            logging.error(error_msg)
            print(error_msg)
        
        time.sleep(60)  # Vérification toutes les 60 secondes

def animate(i):
    """Met à jour le graphique en temps réel"""
    with stats_lock:
        ax1, ax2, ax3 = plt.gcf().axes
        ax1.clear()
        ax2.clear()
        ax3.clear()
        
        for api_name, data in stats.items():
            # Vérifier que les listes ont la même longueur
            min_length = min(
                len(data["times"]),
                len(data["response_times"]),
                len(data["status_codes"]),
                len(data["availability"])
            )
            if min_length == 0:
                continue  # Skip if no data
            
            times = data["times"][-min_length:]
            response_times = data["response_times"][-min_length:]
            status_codes = data["status_codes"][-min_length:]
            availability = data["availability"][-min_length:]
            
            # Graphique du temps de réponse
            ax1.plot(times, response_times, label=api_name)
            ax1.set_title("Temps de réponse (ms)")
            ax1.legend()
            
            # Graphique des codes statut
            ax2.plot(times, status_codes, label=api_name)
            ax2.set_title("Codes Statut HTTP")
            ax2.legend()
            
            # Graphique de disponibilité
            ax3.plot(times, availability, label=api_name)
            ax3.set_title("Disponibilité (1=OK, 0=KO)")
            ax3.legend()

def start_realtime_plot():
    """Démarre le graphique en temps réel"""
    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(15, 10))
    plt.tight_layout()
    ani = animation.FuncAnimation(fig, animate, interval=5000, cache_frame_data=False)  # Mise à jour toutes les 5 secondes
    plt.show()
    return ani

def main():
    """Point d'entrée principal"""
    # Lancer un thread pour chaque API
    for api_name, api_info in APIS.items():
        thread = threading.Thread(target=check_api, args=(api_name, api_info))
        thread.daemon = True
        thread.start()
    
    # Lancer le graphique en temps réel
    ani = start_realtime_plot()
    
    # Garder le programme en marche
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("Arrêt du monitoring")

if __name__ == "__main__":
    main()