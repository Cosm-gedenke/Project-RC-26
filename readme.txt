Projeto de redes desenvolvido por Leonardo Guerreiro(istid - 114011) e Laura <algo>.

O projeto pode tem as seguintes flags:

-m peerport - utilizada para definir a porta do user client(relevante para passar ficheiros via P2P)
-n DSIP - o servidor de Directory Server utilizado com o seu IP address
-p DSport - a porta do servidor de Directory Server
-d Debug - flag adicional, não recomendada para uso normal, parte o fucionamento normal do P2P de modo a testar funcionalidades.

por sua vez quando iniciada a aplicação sendo que uma das flags é necessaria para iniciar- ./project -m <port>, os seguintes comandos estão disponiveis para utilização
login - login <userid> <password>; dá login ao seu utilizador.
unregister - unregister; se estiver logged in,  da unregister a conta no servidor.
logout - logout; se estiver logged in, dá logout na sua conta local.
publish - publish <filename> <label>; dado um ficheiro e um label, publica no directory server para ser utilizado.
remove - remove <filename>; remove o seu ficheiro de ser disponibilizado no directory server.
list - list; lista todos os ficheiros disponiveis no Directory Server.
versions - versions <filename>; lista todas as versões disponiveis de um certo ficheiro.
get - get <filename>; encontra e dá download a uma das versões disponiveis de um certo ficheiro.
exit - exit; sai da aplicação

o projeto por sua vez esta dividido por diretorias como app(para a logica de handling dos comandos do utilizador),
conn(para funções auxiliares relevantes para comunicação), server(para o servidor peer to peer), user_api(funçoes que sao chamadas na app)

é importante mencionar que, qualquer ficheiro que se queira publicar, tem de ser feito sobre a diretoria de /files, esta deve ser criada no inicio da aplicação.
a razão por detrás segue que a diretoria de ficheiros e aquelas que tem codigo tem de ser separadas. Por sua vez também dá nos maiores garantias de segurança na questão
de p2p, onde conseguimos sempre salvaguardar que qualquer ficheiro acedido encontra-se de facto nessa diretoria.

para dar build e correr basta make; ./project -m <porta>
O projeto não foi feito com auxilio de inteligencia artificial.
