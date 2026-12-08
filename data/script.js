document.addEventListener("DOMContentLoaded",function() {
//Tout notre code ecrit ici
//Executer seulement lorsque le DOM est completement chargé


//Selectioner les boutons
const boutons = document.querySelectorAll("button");

//Afficher dans la console

console.log("fait par nous", boutons);
boutons.forEach(boutonSelectionner=>{
    let FlecheEST_State=false
    let FlecheOUEST_State=false
    let data={}
    //Cliquer sur le bouton
    boutonSelectionner.addEventListener("click",function(){
    
        //Creation de la donnee a envoyr sous forme d'objet
        const id=boutonSelectionner.id;
        if(id==="Vert"){
            FlecheEST_State=!FlecheEST_State
            data={ledEST:FlecheEST_State};
        }else{
            FlecheOUEST_State=!FlecheOUEST_State
            data={ledOUEST:FlecheOUEST_State};
        }

        //Envoi de la requete POST
        let url=id=="Vert"?"/ledEst-control":"/ledOuest-control"

        console.log("url" ,url,id)
        
        fetch(url,{
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(data)
        })
        .then(response => response.json())
        .then(data =>{
            //Recuperer l'élement html pour afficher le message de retour
            const span= document.querySelector("span")
            span.textContent = data.led==="Vert"? "La DEL est verte" : "La DEL est rouge" //:"La DEL est jaune"

            //Couler de fond du span selon l'état de la DEL
            span.style.backgroundColor=data.led==="ON"? "green": "red" // : "yellow"
        })
    })

})


})
